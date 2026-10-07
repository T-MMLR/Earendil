#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_POOL_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_POOL_H

#include <common/Asserts.h> // ASSERT, ASSERT_DEBUG, ASSERT_N_EQUAL
#include <common/Handle.h> // Handle

#include <graphics/resources/private/IResourcePool.h> // IResourcePool
#include <graphics/resources/ResourceTypeRegistry.h> // ResourceDescConcept
#include <graphics/resources/ResourceManager.h> // ResourceManager
#include <graphics/IGraphicsLogicalDevice.h> // IGraphicsLogicalDevice

#include <cstdint> // std::uint8_t
#include <cstddef> // std::size_t
#include <algorithm> // std::stable_partition
#include <limits> // std::numeric_limits
#include <optional> // std::optional, std::nullopt
#include <memory> // std::unique_ptr
#include <vector> // std::vector
#include <utility> // std::reference_wrapper, std::pair

namespace Earendil::Graphics::Resources
{
	template<ResourceDescConcept ResourceDescT>
	class ResourcePool final : public IResourcePool
	{
	public:
		using ResourceCreationDescType = ResourceDescT;

	private:
		struct ResourceAllocationBlock
		{
		public:
			/**
			 * @brief Generation index. In case someone tries to access the resource with an outdated Handle,
			 * the generation indices can be compared
			 */
			std::uint32_t Generation;
			bool Free;
			bool IsExternalResource;
			// We are wasting bytes because of padding but that's not an issue right now

			ResourceDescT ResourceDesc;
			// Can be nullptr while not created, but must be valid for external resources
			void* NativeResource;
		};

	public:
		ResourcePool(IGraphicsLogicalDevice& Owner) noexcept;

		virtual ~ResourcePool() override;
		virtual Earendil::Handle CreateResource(const void *CreationDesc, bool Allocate) override;
		virtual Earendil::Handle AddExternalResource(const void *CreationDesc, void *NativeResource) override;
		virtual void ReleaseResource(Earendil::Handle ResourceHandle, bool ReleaseIfExternal = false) override;
		virtual std::size_t ReleaseAllResources() override;
		virtual bool HasResource(Earendil::Handle ResourceHandle) const override;
		virtual bool IsEmpty() const override;
		virtual ResourceState GetResourceState(Earendil::Handle ResourceHandle) const override;
		virtual bool IsExternal(Earendil::Handle ResourceHandle) const override;
		virtual std::size_t GetResourceCount() const override;

	private:
		std::pair<Earendil::Handle, ResourceAllocationBlock*> CreateResourceInternal(const ResourceDescT& Desc);

		void AllocateResource(Earendil::Handle ResourceHandle);

		// This is an expensive operation that shouldn't be called often, only if memory starts to be very fragmented
		// It will invalidate all handles, this is not exposed as part of the public API
		void DeleteFreeBlocks();

		/**
		 * @brief Don't keep these pointers around : they may move in memory, just use for local processing and discard.
		 * @param ResourceHandle
		 * @return
		 */
		ResourceDescT *GetResourceCreationDesc(Earendil::Handle ResourceHandle) const;

	private:
		std::optional<typename std::vector<std::size_t>::iterator> GetFirstFreeBlockIndex();
		void ReleaseBlock(ResourceAllocationBlock& Block, bool ReleaseIfExternal);

	private:
		// Instead of a reference, which prevents moving or copy assignment
		std::reference_wrapper<IGraphicsLogicalDevice> Owner;
		/**
		 * @brief Backing storage for all resources. Some of these might be marked as free, the actual number of resources might be lower than Resources.size()
		 */
		std::vector<ResourceAllocationBlock> Resources{};
		std::vector<std::size_t> FreeAllocationBlocks{};
		/**
		 * @brief Actual number of resource blocks.
		 */
		std::size_t UsedBlocksCount{ 0 };

	};

	template<ResourceDescConcept ResourceDescT>
	inline ResourcePool<ResourceDescT>::ResourcePool(IGraphicsLogicalDevice& Owner) noexcept : Owner{ Owner }, Resources{}, FreeAllocationBlocks{}, UsedBlocksCount{ 0 }
	{
	}

	template<ResourceDescConcept ResourceDescT>
	inline ResourcePool<ResourceDescT>::~ResourcePool()
	{
		// When destroying the resource pool, we no longer have access to the ResourceManager, from which we could get the ResourceTypeRegistry
		// and obtain callbacks to destroy the native resources.
		ASSERT(IsEmpty());
	}

	template<ResourceDescConcept ResourceDescT>
	inline Earendil::Handle ResourcePool<ResourceDescT>::CreateResource(const void *CreationDesc, bool Allocate)
	{
		ASSERT_N_EQUAL(CreationDesc, nullptr);

		const ResourceDescT *desc{ static_cast<const ResourceDescT*>(CreationDesc) };
		Earendil::Handle handle{ CreateResourceInternal(*desc).first };
		if (Allocate)
		{
			AllocateResource(handle);
		}

		return handle;
	}

	template<ResourceDescConcept ResourceDescT>
	inline Earendil::Handle ResourcePool<ResourceDescT>::AddExternalResource(const void *CreationDesc, void *NativeResource)
	{
		ASSERT_N_EQUAL(CreationDesc, nullptr);
		ASSERT_N_EQUAL(NativeResource, nullptr);

		const ResourceDescT *desc{ static_cast<const ResourceDescT*>(CreationDesc) };
		auto [handle, block]{ CreateResourceInternal(*desc) };
		ASSERT_N_EQUAL(block, nullptr);
		block->IsExternalResource = true;
		block->NativeResource = NativeResource;
		return handle;
	}

	template<ResourceDescConcept ResourceDescT>
	inline void ResourcePool<ResourceDescT>::ReleaseResource(Earendil::Handle ResourceHandle, bool ReleaseIfExternal /*= false*/)
	{
		ASSERT(ResourceHandle.IsValid());
		ASSERT(HasResource(ResourceHandle));

		ResourceAllocationBlock& block{ Resources[ResourceHandle.GetIndex()] };
		ReleaseBlock(block, ReleaseIfExternal);

		// Add index to free list
		for (auto it{ FreeAllocationBlocks.begin() }; it != FreeAllocationBlocks.end(); ++it)
		{
			// Invalid free block index, just replace the value
			if (*it >= Resources.size())
			{
				*it = ResourceHandle.GetIndex();
				return;
			}
		}

		FreeAllocationBlocks.push_back(ResourceHandle.GetIndex());
	}

	template<ResourceDescConcept ResourceDescT>
	inline std::size_t ResourcePool<ResourceDescT>::ReleaseAllResources()
	{
		std::size_t count{ 0 };

		for (ResourceAllocationBlock& block : Resources)
		{
			if (!block.Free)
			{
				ReleaseBlock(block, true);
				++count;
			}
		}

		Resources.clear();
		FreeAllocationBlocks.clear();
		UsedBlocksCount = 0;
		return count;
	}

	template<ResourceDescConcept ResourceDescT>
	inline std::pair<Earendil::Handle, typename ResourcePool<ResourceDescT>::ResourceAllocationBlock*> ResourcePool<ResourceDescT>::CreateResourceInternal(const ResourceDescT& Desc)
	{
		Earendil::Handle returned_handle{ Earendil::INVALID_HANDLE };
		ResourceAllocationBlock *returned_block{ nullptr };

		auto candidate_free_block{ GetFirstFreeBlockIndex() };
		if (candidate_free_block.has_value())
		{
			std::size_t free_index{ *candidate_free_block.value() };
			if (free_index >= (std::numeric_limits<std::uint32_t>::max)())
			{
				return std::make_pair(INVALID_HANDLE, nullptr);
			}

			ResourceAllocationBlock& block{ Resources[*candidate_free_block.value()] };
			ASSERT(block.Free);

			// If the generation incrementation will reach invalid number (or overflow), log warning and loop back to first valid value
			if (block.Generation >= Earendil::INVALID_HANDLE_NUMBER - 1)
			{
				block.Generation = 0;
			}
			else
			{
				block.Generation++;
			}
			block.Free = false;
			block.IsExternalResource = false;
			// Copy the creation desc
			block.ResourceDesc = Desc;
			ASSERT_EQUAL(block.NativeResource, nullptr);
			block.NativeResource = nullptr;

			// Remove the index of the block from the free list, candidate_free_block.value() being an iterator
			FreeAllocationBlocks.erase(candidate_free_block.value());
			returned_handle = Earendil::Handle{ static_cast<std::uint32_t>(free_index), block.Generation};
			returned_block = &block;
		}
		else
		{
			std::size_t new_index{ Resources.size() };
			
			if (new_index >= (std::numeric_limits<std::uint32_t>::max)())
			{
				return std::make_pair(INVALID_HANDLE, nullptr);
			}
			// Copy the creation desc
			returned_block = &Resources.emplace_back(0, false, false, Desc, nullptr);
			returned_handle = Earendil::Handle{ static_cast<std::uint32_t>(new_index), 0u};
		}
		++UsedBlocksCount;
		ASSERT(UsedBlocksCount <= Resources.size());
		return std::make_pair(returned_handle, returned_block);
	}

	template<ResourceDescConcept ResourceDescT>
	inline void ResourcePool<ResourceDescT>::AllocateResource(Earendil::Handle ResourceHandle)
	{
		ASSERT(HasResource(ResourceHandle));

		const ResourceTypeInfo& info{ Owner.get().GetResourceManager().GetResourceTypeRegistry().GetResourceTypeInfo(ResourceDescT::ResourceTypeID)};
		ASSERT(info.Callbacks.IsValid());

		ResourceAllocationBlock& block{ Resources[ResourceHandle.GetIndex()] };
		ASSERT_EQUAL(block.NativeResource, nullptr);
		ASSERT_EQUAL(block.Free, false);
		ASSERT_EQUAL(block.IsExternalResource, false);

		block.NativeResource = info.Callbacks.CreateResource(Owner.get(), ResourceDescT::ResourceTypeID, &block.ResourceDesc);
	}

	template<ResourceDescConcept ResourceDescT>
	inline void ResourcePool<ResourceDescT>::DeleteFreeBlocks()
	{
		// Reorders the element of Resources vector, keeping their original order but separating in two groups according to the predicate
		auto it{ std::stable_partition(Resources.begin(), Resources.end(), [](const ResourceAllocationBlock &block) {
				// Keep all blocks in used (Free == false) at the beginning
				return block.Free == false;
			})
		};

		// The free list should be cleared, but the memory stays allocated
		FreeAllocationBlocks.clear();
		// Depending on the implementation, it may not shrink capacity to size (freeing the memory, potentially causing a reallocation)
		FreeAllocationBlocks.shrink_to_fit();

		// All the elements from it to the end are the blocks with Free == true
		Resources.erase(it, Resources.end());
	}

	template<ResourceDescConcept ResourceDescT>
	inline bool ResourcePool<ResourceDescT>::HasResource(Earendil::Handle ResourceHandle) const
	{
		ASSERT(ResourceHandle.IsValid());
		return GetResourceState(ResourceHandle) != ResourceState::NOT_EXISTS;
	}

	template<ResourceDescConcept ResourceDescT>
	inline bool ResourcePool<ResourceDescT>::IsEmpty() const
	{
		return GetResourceCount() == 0;
	}

	template<ResourceDescConcept ResourceDescT>
	inline ResourceState ResourcePool<ResourceDescT>::GetResourceState(Earendil::Handle ResourceHandle) const
	{
		if (!ResourceHandle.IsValid())
		{
			return ResourceState::NOT_EXISTS;
		}

		if (ResourceHandle.GetIndex() >= Resources.size())
		{
			return ResourceState::NOT_EXISTS;
		}

		const ResourceAllocationBlock& block{ Resources[ResourceHandle.GetIndex()] };
		if (block.Free || !ResourceHandle.DoGenerationMatch(block.Generation))
		{
			return ResourceState::NOT_EXISTS;
		}

		return block.NativeResource == nullptr ? ResourceState::CREATED_NOT_ALLOCATED : ResourceState::ALLOCATED;
	}

	template<ResourceDescConcept ResourceDescT>
	inline bool ResourcePool<ResourceDescT>::IsExternal(Earendil::Handle ResourceHandle) const
	{
		ASSERT(HasResource(ResourceHandle));
		return Resources[ResourceHandle.GetIndex()].IsExternalResource;
	}

	template<ResourceDescConcept ResourceDescT>
	inline std::size_t ResourcePool<ResourceDescT>::GetResourceCount() const
	{
		ASSERT(UsedBlocksCount <= Resources.size());
		// Resources.size() might be higher because it can contain free blocks
		return UsedBlocksCount;
	}

	template<ResourceDescConcept ResourceDescT>
	inline ResourceDescT* ResourcePool<ResourceDescT>::GetResourceCreationDesc(Earendil::Handle ResourceHandle) const
	{
		// Only check in DEBUG configuration builds, as this does the same computation twice, and this is usually called in a hot path.
		ASSERT_DEBUG(HasResource(ResourceHandle));
		if (!ResourceHandle.IsValid())
		{
			return nullptr;
		}

		if (Resources.size() >= ResourceHandle.GetIndex())
		{
			return nullptr;
		}

		return Resources[ResourceHandle.GetIndex()].ResourceDesc;
	}

    template<ResourceDescConcept ResourceDescT>
	inline std::optional<typename std::vector<std::size_t>::iterator> ResourcePool<ResourceDescT>::GetFirstFreeBlockIndex()
	{
		for (auto it{ FreeAllocationBlocks.begin() }; it != FreeAllocationBlocks.end(); ++it)
		{
			if (*it < Resources.size())
			{
				return it;
			}
		}

		return std::nullopt;
	}

	template<ResourceDescConcept ResourceDescT>
	inline void ResourcePool<ResourceDescT>::ReleaseBlock(ResourceAllocationBlock& Block, bool ReleaseIfExternal)
	{
		// Releasing an already free block is not allowed
		ASSERT_EQUAL(Block.Free, false);

		// Only destroy the native resource if it exists
		// For external resources, only release if ReleaseIfExternal is true
		if (Block.NativeResource && (!Block.IsExternalResource || ReleaseIfExternal))
		{
			const ResourceTypeInfo& info{ Owner.get().GetResourceManager().GetResourceTypeRegistry().GetResourceTypeInfo(ResourceDescT::ResourceTypeID) };
			ASSERT(info.Callbacks.IsValid());
			info.Callbacks.DestroyResource(Owner.get(), ResourceDescT::ResourceTypeID, Block.NativeResource);
		}

		Block.NativeResource = nullptr;
		Block.Free = true;
		// Keep the generation !

		// Manually call the destructor
		Block.ResourceDesc.~ResourceDescT();
		--UsedBlocksCount;
		ASSERT(UsedBlocksCount <= Resources.size());
	}
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_POOL_H