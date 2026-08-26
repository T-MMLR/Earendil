#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_CREATION_DESC_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_CREATION_DESC_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/Guid.h> // Guid

#include <string> // std::string
#include <concepts> // std::same_as, std::derived_from
#include <type_traits> // std::is_polymorphic_v, std::remove_cvref_t

namespace Earendil::Graphics::Resources
{
	/**
	 * D3D12 : D3D12_HEAP_TYPE
	 * 
	 * https://therealmjp.github.io/posts/gpu-memory-pool/
	 * https://asawicki.info/news_1755_untangling_direct3d_12_memory_heap_types_and_pools
	 */
	enum class ResourceAllocationFlags
	{
		/**
		 * @brief Fastest GPU memory heap. No CPU access. Allows resource transitions.
		 * D3D12 : D3D12_HEAP_TYPE_DEFAULT
		 */
		HINT_ALLOCATE_GPU_MEMORY_NO_CPU_ACCESS,
		HINT_ALLOCATE_SYSTEM_MEMORY,
		/**
		 * @brief CPU writable GPU memory, but slow bandwidth. Usually for uploading resource data before copying to HINT_ALLOCATE_GPU_MEMORY_NO_CPU_ACCESS (CPU write once, GPU read once and copy somewhere else).
		 * Only buffers can use this type, not textures.
		 * D3D12 : D3D12_HEAP_TYPE_UPLOAD, can then be written to using Map()
		 * See : https://microsoft.github.io/DirectX-Specs/d3d/D3D12GPUUploadHeaps.html
		 */
		UPLOAD_CPU_TO_GPU,
		/**
		 * @brief GPU to CPU readback.
		 * Only buffers can use this type, not textures.
		 * D3D12 : D3D12_HEAP_TYPE_READBACK
		 */
		READBACK_GPU_TO_CPU,
		REBAR,
	};

	class BaseCreationDesc
	{
	public:
		BaseCreationDesc([[maybe_unused]] std::string ResourceDebugName) noexcept;

		const std::string& GetResourceName() const;
	private:
#if defined(EARENDIL_DEBUG)
		std::string ResourceDebugName;
#endif
		// Resource flags
		// Allocation hints

	};

	/**
	 * Concept that specifies what is a resource creation description type :
	 * - A static variable named "ResourceTypeID", of type Guid
	 */
	template<typename T>
	concept ResourceCreationDesc = requires
	{
		requires std::same_as<std::remove_cvref_t<decltype(T::ResourceTypeID)>, Earendil::Guid>;
		requires std::derived_from<T, BaseCreationDesc>;
		// Allow inheritance but no vtable/vptr, to avoid using too much memory in the ResourcePool
		requires !std::is_polymorphic_v<T>;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_CREATION_DESC_H