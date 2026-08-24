#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_POOL_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_POOL_H

#include <common/Asserts.h> // ASSERT, ASSERT_DEBUG, ASSERT_N_EQUAL
#include <common/Handle.h> // Handle

#include <graphics/resources/ResourceTypeRegistry.h> // ResourceCreationDesc

#include <cstdint> // std::uint8_
#include <algorithm> // std::stable_partition
#include <limits> // std::numeric_limits
#include <optional> // std::optional, std::nullopt
#include <memory> // std::unique_ptr
#include <vector> // std::vector
#include <utility> // std::reference_wrapper

namespace Earendil::Graphics
{
	class IGraphicsLogicalDevice;
}

namespace Earendil::Graphics::Resources
{
	enum class ResourceState
	{
		NOT_EXISTS, // IResourcePool::HasResource returns false
		CREATED_NOT_ALLOCATED,
		ALLOCATED
	};

	/**
	 * Base interface for resource pool.
	 */
	class IResourcePool
	{
	public:
		virtual Earendil::Handle CreateResource(const void *CreationDesc, bool Allocate) = 0;
		virtual void ReleaseResource(Earendil::Handle ResourceHandle) = 0;
		virtual bool HasResource(Earendil::Handle ResourceHandle) const = 0;
		virtual bool IsEmpty() const = 0;
		virtual ResourceState GetResourceState(Earendil::Handle ResourceHandle) const = 0;
		// virtual std::size_t GetNumResources() const = 0;
		// TODO : maybe add a query method for number of resources
	};

	template<ResourceCreationDesc ResourceDescT>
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
			// We are wasting bytes because of padding but that's not an issue right now

			ResourceDescT ResourceCreationDesc;
			void* NativeResource;
		};

	public:
		ResourcePool(IGraphicsLogicalDevice& Owner) noexcept;

		virtual Earendil::Handle CreateResource(const void *CreationDesc, bool Allocate) override;
		virtual void ReleaseResource(Earendil::Handle ResourceHandle) override;
		virtual bool HasResource(Earendil::Handle ResourceHandle) const override;
		virtual bool IsEmpty() const override;
		virtual ResourceState GetResourceState(Earendil::Handle ResourceHandle) const override;

	private:
		Earendil::Handle CreateResourceInternal(const ResourceDescT& Desc);

		void AllocateResource(Earendil::Handle ResourceHandle);

		// This is an expensive operation that shouldn't be called often, only if memory starts to be very fragmented
		void DeleteFreeBlocks();

		/**
		 * @brief Don't keep these pointers around : they may move in memory, just use for local processing and discard.
		 * @param ResourceHandle
		 * @return
		 */
		ResourceDescT *GetResourceCreationDesc(Earendil::Handle ResourceHandle) const;

	private:
		std::optional<typename std::vector<std::size_t>::iterator> GetFirstFreeBlockIndex();

	private:

		// Instead of a  reference, which prevents moving or copy assignment
		std::reference_wrapper<IGraphicsLogicalDevice> Owner;
		std::vector<ResourceAllocationBlock> Resources{};
		std::vector<std::size_t> FreeAllocationBlocks{};
		std::size_t UsedBlocksCount{ 0 };
	};

	template<ResourceCreationDesc ResourceDescT>
	inline ResourcePool<ResourceDescT>::ResourcePool(IGraphicsLogicalDevice& Owner) noexcept : Owner{ Owner }
	{
	}

	template<ResourceCreationDesc ResourceDescT>
	inline Earendil::Handle ResourcePool<ResourceDescT>::CreateResource(const void *CreationDesc, bool Allocate)
	{
		ASSERT_N_EQUAL(CreationDesc, nullptr);

		const ResourceDescT *desc{ static_cast<const ResourceDescT *>(CreationDesc) };
		Earendil::Handle handle{ CreateResourceInternal(*desc) };
		if (Allocate)
		{
			AllocateResource(handle);
		}

		return handle;
	}

	template<ResourceCreationDesc ResourceDescT>
	inline void ResourcePool<ResourceDescT>::ReleaseResource(Earendil::Handle ResourceHandle)
	{
		ASSERT(ResourceHandle.IsValid());
		ASSERT(HasResource(ResourceHandle));

		ResourceAllocationBlock& block{ Resources[ResourceHandle.GetIndex()] };
		block.Free = true;
		// Keep the generation !

		// Manually call the destructor
		block.ResourceCreationDesc.~ResourceDescT();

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

	template<ResourceCreationDesc ResourceDescT>
	inline Earendil::Handle ResourcePool<ResourceDescT>::CreateResourceInternal(const ResourceDescT& Desc)
	{
		Earendil::Handle returned_handle{ Earendil::INVALID_HANDLE };

		auto candidate_free_block{ GetFirstFreeBlockIndex() };
		if (candidate_free_block.has_value())
		{
			std::size_t free_index{ *candidate_free_block.value() };
			if (free_index >= (std::numeric_limits<std::uint32_t>::max)())
			{
				return INVALID_HANDLE;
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
			// Copy the creation desc
			block.ResourceCreationDesc = Desc;
			ASSERT_EQUAL(block.NativeResource, nullptr);
			block.NativeResource = nullptr;

			// Remove the index of the block from the free list, candidate_free_block.value() being an iterator
			FreeAllocationBlocks.erase(candidate_free_block.value());
			returned_handle = Earendil::Handle{ static_cast<std::uint32_t>(free_index), block.Generation};
		}
		else
		{
			std::size_t new_index{ Resources.size() };
			
			if (new_index >= (std::numeric_limits<std::uint32_t>::max)())
			{
				return INVALID_HANDLE;
			}
			// Copy the creation desc
			Resources.emplace_back(0, false, Desc, nullptr);
			returned_handle = Earendil::Handle{ static_cast<std::uint32_t>(new_index), 0u};
		}
		UsedBlocksCount++;
		return returned_handle;
	}

	template<ResourceCreationDesc ResourceDescT>
	inline void ResourcePool<ResourceDescT>::AllocateResource(Earendil::Handle ResourceHandle)
	{
		ASSERT(HasResource(ResourceHandle));

		const ResourceTypeInfo& info{ Owner.get().GetResourceManager().GetResourceTypeRegistry().GetResourceTypeInfo(ResourceDescT::ResourceTypeID)};
		ASSERT(info.Callbacks.IsValid());

		ResourceAllocationBlock& block{ Resources[ResourceHandle.GetIndex()] };
		ASSERT_EQUAL(block.NativeResource, nullptr);

		block.NativeResource = info.Callbacks.CreateResource(ResourceDescT::ResourceTypeID, &block.ResourceCreationDesc);
	}

	template<ResourceCreationDesc ResourceDescT>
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

	template<ResourceCreationDesc ResourceDescT>
	inline bool ResourcePool<ResourceDescT>::HasResource(Earendil::Handle ResourceHandle) const
	{
		/*if (!ResourceHandle.IsValid())
		{
			return false;
		}

		if (Resources.size() >= ResourceHandle.GetIndex())
		{
			return false;
		}

		const ResourceAllocationBlock& block{ Resources[ResourceHandle.GetIndex()] };
		return !block.Free && ResourceHandle.DoGenerationMatch(block.Generation);*/
		return GetResourceState(ResourceHandle) != ResourceState::NOT_EXISTS;
	}

	template<ResourceCreationDesc ResourceDescT>
	inline bool ResourcePool<ResourceDescT>::IsEmpty() const
	{
		return UsedBlocksCount == 0;
	}

	template<ResourceCreationDesc ResourceDescT>
	inline ResourceState ResourcePool<ResourceDescT>::GetResourceState(Earendil::Handle ResourceHandle) const
	{
		if (!ResourceHandle.IsValid())
		{
			return ResourceState::NOT_EXISTS;
		}

		if (Resources.size() >= ResourceHandle.GetIndex())
		{
			return ResourceState::NOT_EXISTS;
		}

		const ResourceAllocationBlock& block{ Resources[ResourceHandle.GetIndex()] };
		if (block.Free || ResourceHandle.DoGenerationMatch(block.Generation))
		{
			return ResourceState::NOT_EXISTS;
		}

		return block.NativeResource == nullptr ? ResourceState::CREATED_NOT_ALLOCATED : ResourceState::ALLOCATED;
	}

	template<ResourceCreationDesc ResourceDescT>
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

		return Resources[ResourceHandle.GetIndex()];
	}

	/*template<ResourceCreationDesc ResourceDescT>
	inline std::optional<typename std::vector<typename ResourcePool<ResourceDescT>::ResourceAllocationBlock>::const_iterator> ResourcePool<ResourceDescT>::GetFirstFreeBlockIndex() const
	{

	}*/

    template<ResourceCreationDesc ResourceDescT>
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
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_POOL_H