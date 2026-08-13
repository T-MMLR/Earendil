#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_MANAGER_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_MANAGER_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/Assert.h> // ASSERT, ASSERT_DEBUG
#include <common/Handle.h> // Handle

#include <graphics/IGraphicsDevice.h> // IGraphicsDevice
#include <graphics/resources/ResourceTypeRegistry.h> // ResourceTypeRegistry

#include <vector> // std::vector
#include <memory> // std::unique_ptr
#include <optional> // std::optional, std::nullopt
#include <limits> // std::numeric_limits
#include <algorithm> // std::stable_partition

namespace Earendil::Graphics::Resources
{
	// Needs to be thread safe, ideally in the future, the renderer will create resources on a separate thread

	

	template<typename ResourceDescT>
	class ResourcePool
	{
	public:		
		Earendil::Handle AllocateResource(const ResourceDescT& Desc)
		{
			// ResourceTypes.get()->GetResourceTypeInfo(ResourceDescT::ResourceTypeID);
			Earendil::Handle returned_handle{ Earendil::INVALID_HANDLE };

			auto candidate_free_block{ GetFirstFreeBlockIndex() };
			if (candidate_free_block.has_value())
			{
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
				block.Resource = Desc;

				// Remove the index of the block from the free list, candidate_free_block.value() being an iterator
				FreeAllocationBlocks.erase(candidate_free_block.value());
				returned_handle = Earendil::Handle{
					.Index = *candidate_free_block.value(),
					.Generation = block.Generation
				};
			}
			else
			{
				Resources.emplace_back(0, false, Desc);
				returned_handle = Earendil::Handle{
					.Index = Resources.size() - 1,
					.Generation = 0
				};
			}
			UsedBlocksCount++;
			return returned_handle;
		}

		void ReleaseResource(Earendil::Handle ResourceHandle)
		{
			ASSERT(HasResource(ResourceHandle));

			ResourceAllocationBlock& block{ Resource[ResourceHandle.GetIndex()] };
			block.Free = true;
			// Keep the generation !

			// Manually call the destructor
			block.Resource.~ResourceDescT();
			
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

		// This is an expensive operation that shouldn't be called often, only if memory starts to be very fragmented
		void DeleteFreeBlocks()
		{
			// Reorders the element of Resources vector, keeping their original order but separating in two groups according to the predicate
			auto it{ std::stable_partition(Resources.begin(), Resources.end(), [](const ResourceAllocationBlock& block) {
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
		

		bool HasResource(Earendil::Handle ResourceHandle) const
		{
			if (!ResourceHandle.IsValid())
			{
				return false;
			}

			if (Resources.size() >= ResourceHandle.GetIndex())
			{
				return false;
			}

			const ResourceAllocationBlock& block{ Resource[ResourceHandle.GetIndex()] };
			return !block.Free && ResourceHandle.DoGenerationMatch(block.Generation);
		}

		/**
		 * @brief Don't keep these pointers around : they may move in memory, just use for local processing and discard.
		 * @param ResourceHandle 
		 * @return 
		 */
		ResourceDescT* GetResource(Earendil::Handle ResourceHandle) const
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

			return Resource[ResourceHandle.GetIndex()];
		}

	private:
		std::optional<decltype(FreeAllocationBlocks)::const_iterator> GetFirstFreeBlockIndex() const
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

			ResourceDescT Resource;
		};

		// This is a reference, which prevents moving or copy assignment but it's fine here !
		IGraphicsDevice& Owner;
		// Owned ResourceTypeRegistry
		std::unique_ptr<ResourceTypeRegistry> ResourceTypeRegistry;
		std::vector<ResourceAllocationBlock> Resources;
		std::vector<std::size_t> FreeAllocationBlocks;
		std::size_t UsedBlocksCount{ 0 };
	};
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_MANAGER_H