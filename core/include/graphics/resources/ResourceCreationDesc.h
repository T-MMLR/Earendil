#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_CREATION_DESC_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_CREATION_DESC_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/Guid.h> // Guid
#include <common/Handle.h> // Handle
#include <common/Bitflag.h> // ENUM_BITFLAG_OPERATORS, BitFlag

#include <string> // std::string
#include <concepts> // std::same_as, std::derived_from
#include <cstdint> // std::uint8_t
#include <type_traits> // std::is_polymorphic_v, std::remove_cvref_t, std::underlying_type_t
#include <cstddef> // std::size_t

namespace Earendil::Graphics::Resources
{
	enum class ResourceFlags : std::uint8_t
	{
		NONE = 0,
		/**
		 * @brief Hints the allocator that this resource is transient/short lived. The allocator is free to ignore it.
		 * This may be useful in a render graph architecture.
		 */
		HINT_TRANSIENT = 1 << 0,
		ALLOW_RESOURCE_ALIASING = 1 << 1,
		/**
		 * @brief D3D12 committed resource.
		 */
		DEDICATED_ALLOCATION = 1 << 2,
	};

	/**
	 * Mutually exclusive.
	 * 
	 * https://therealmjp.github.io/posts/gpu-memory-pool/
	 * https://asawicki.info/news_1755_untangling_direct3d_12_memory_heap_types_and_pools
	 * 
	 * D3D12 : D3D12_HEAP_TYPE. See ResourceMemoryVisibilityToD3D12_HEAP_TYPE in D3D12ResourceTypes.cpp
	 * Vulkan : VkMemoryPropertyFlagBits
	 * Vulkan Memory Allocator library : VmaMemoryUsage, VmaAllocationCreateFlagBits
	 */
	enum class ResourceMemoryVisibility : std::uint8_t
	{
		/**
		 * @brief Allocation implementation chooses the best/most performant.
		 * 
		 * D3D12 : D3D12_HEAP_TYPE_DEFAULT
		 */
		FASTEST_DEFAULT,
		/**
		 * @brief Fastest GPU memory, not accessible to CPU
		 * 
		 * D3D12 : D3D12_HEAP_TYPE_DEFAULT
		 */
		GPU_ONLY,
		/**
		 * @brief Upload, staging
		 * 
		 * D3D12 : D3D12_HEAP_TYPE_UPLOAD
		 */
		UPLOAD_CPU_VISIBLE_TO_GPU,
		/**
		 * @brief
		 * 
		 * D3D12 : D3D12_HEAP_TYPE_READBACK
		 */
		READBACK_GPU_VISIBLE_TO_CPU,
		/**
		 * @brief ReBAR / UMA friendly / Host-visible VRAM
		 * 
		 * D3D12 : D3D12_HEAP_TYPE_GPU_UPLOAD
		 */
		CPU_VISIBLE_FASTEST_GPU
	};

	/**
	 * @brief I originally wanted to abstract away all notions of buffers and textures and provide a way for each implementation to add their own
	 * resource types but many API still boil down to the differentiation between buffers and textures for resources.
	 * 
	 * Any resource type must declare what kind of resource it corresponds to. This is a coarse kind.
	 */
	enum class ResourceKind
	{
		BUFFER,
		TEXTURE
	};

	// In the future, also add residency hints
	/* enum class ResourceResidency
	{
		DEFAULT,
	    PREFER_GPU_LOCAL,
		PREFER_CPU_LOCAL_GPU_VISIBLE,
	}; */


	// TODO : create constants for common presets

	class EARENDIL_API BaseCreationDesc
	{
	public:
		BaseCreationDesc([[maybe_unused]] std::string ResourceDebugName) noexcept;

		const std::string& GetResourceName() const;
		const std::underlying_type_t<ResourceFlags> GetResourceFlags() const;
		const ResourceMemoryVisibility GetResourceMemoryVisibility() const;

		// Each subclass is free to provide a static function for common validation (independent of underlying graphics API) :
		// static EmptyResult<std::string> Validate(IGraphicsLogicalDevice& Device, Guid ResourceTypeID, const void *CreateDesc)
	private:
#if defined(EARENDIL_DEBUG)
		std::string ResourceDebugName;
#endif
		std::underlying_type_t<ResourceFlags> Flags;
		ResourceMemoryVisibility MemoryVisibilityHint;

	};

	/**
	 * Concept that specifies what is a resource creation description type :
	 * - A static variable named "ResourceTypeID", of type Guid
	 * - A static variable named "Kind", of type ResourceKind
	 * - Publicly derives from BaseCreationDesc
	 * - Non polymorphic type
	 */
	template<typename T>
	concept ResourceDescConcept = requires
	{
		requires std::same_as<std::remove_cvref_t<decltype(T::ResourceTypeID)>, Earendil::Guid>;
		requires std::same_as<std::remove_cvref_t<decltype(T::Kind)>, ResourceKind>;
		requires std::derived_from<T, BaseCreationDesc>;
		// Allow inheritance but no vtable/vptr, to avoid using too much memory in the ResourcePool
		requires !std::is_polymorphic_v<T>;
	};

	class ResourceHandle final
	{
	public:
		Earendil::Handle Resource;
		Earendil::Guid ResourceTypeID;

	public:
		constexpr bool IsValid() const
		{
			// Since there is no notion of invalid Guid, this is just a wrapper over the resource Handle IsValid() method
			return Resource.IsValid();
		}
	};

	class SubResourceRange final
	{
	public:
		std::size_t BaseMipIndex{ 0 };
		std::size_t NumMipLevels{ 1 };
		std::size_t BaseArrayIndex{ 0 };
		std::size_t NumArraySlices{ 1 };
		std::size_t BasePlaneIndex{ 0 };
		std::size_t NumPlanes{ 1 };
	};

	template<ResourceDescConcept T>
	class TypedResourceHandle final : public Earendil::Handle
	{
	public:
		using ResourceDescType = T;

		/* implicit */ TypedResourceHandle(Earendil::Handle Handle) : Earendil::Handle(Handle)
		{ }

		/* implicit */ operator ResourceHandle() const noexcept
		{
			return ResourceHandle{ .Resource = static_cast<Earendil::Handle>(*this), .ResourceTypeID = T::ResourceTypeID };
		}
	};
}

// Global namespace
ENUM_BITFLAG_OPERATORS(Earendil::Graphics::Resources::ResourceFlags)

static_assert(Earendil::BitFlag<Earendil::Graphics::Resources::ResourceFlags>);

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_CREATION_DESC_H