#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_IRESOURCE_POOL_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_IRESOURCE_POOL_H

#include <common/Handle.h> // Handle

#include <cstddef> // std::size_t
#include <cstdint> // std::uint8_t

namespace Earendil::Graphics::Resources
{
	enum class ResourceState : std::uint8_t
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
		virtual ~IResourcePool() noexcept = default;
		virtual Earendil::Handle CreateResource(const void *CreationDesc, bool Allocate) = 0;
		virtual Earendil::Handle AddExternalResource(const void *CreationDesc, void *NativeResource) = 0;
		virtual void ReleaseResource(Earendil::Handle ResourceHandle, bool ReleaseIfExternal = false) = 0;
		/**
		 * Releases all resources, even external resources (equivalent of ReleaseIfExternal = true)
		 */
		virtual std::size_t ReleaseAllResources() = 0;
		virtual bool HasResource(Earendil::Handle ResourceHandle) const = 0;
		virtual bool IsEmpty() const = 0;
		virtual ResourceState GetResourceState(Earendil::Handle ResourceHandle) const = 0;
		virtual bool IsExternal(Earendil::Handle ResourceHandle) const = 0;
		virtual std::size_t GetResourceCount() const = 0;
		// There is a query method for the resource desc in the template implementation (see ResourcePool.h)
		// TODO : add a query method for the element stride (buffer) and row pitch (texture)
		/**
		 * @brief For a buffer, this is expected to return the elements stride (including padding), for a texture, this is expected to return the row pitch (with padding). In bytes. 
		 */
		// virtual std::size_t GetStrideInBytes(Earendil::Handle ResourceHandle) const = 0;
		/**
		 * @brief Use GetCopyableFootprints, GetRequiredIntermediateSize and GetResourceAllocationInfo/GetResourceAllocationInfo1
		 * Provide a way to query for padding (to get memory waste).
		 * @return 
		 */
		// virtual std::size_t GetResourceSizeInBytes(Earendil::Handle ResourceHandle) const = 0;
		// TODO : maybe add a query method for resource size in bytes
		// TODO : add a query method for native resource ptr
	};
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_IRESOURCE_POOL_H