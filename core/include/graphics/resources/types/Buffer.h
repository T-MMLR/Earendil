#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_BUFFER_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_BUFFER_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <graphics/resources/ResourceCreationDesc.h> // ResourceDescConcept, BaseCreationDesc, TypedResourceHandle

#include <common/Guid.h>
#include <common/Bitflag.h> // ENUM_BITFLAG_OPERATORS, BitFlag

#include <string> // std::string
#include <cstddef> // std::size_t
#include <cstdint> // std::uint16_t
#include <type_traits> // std::underlying_type_t
#include <utility> // std::to_underlying

namespace Earendil::Graphics::Resources
{
	/**
	 * @brief An enum flags used to indicate in which ways the buffer will be used.
	 * 
	 * To inform about the frequency of reads/writes, please express it using the ResourceMemoryVisibility field in BaseCreationDesc.
	 */
	enum class BufferUsageFlags : std::uint16_t
	{
		NONE = 0,

		// Input Assembler

		/**
		 * @brief 
		 * 
		 * D3D12 : D3D12_VERTEX_BUFFER_VIEW
		 * Vulkan : VK_BUFFER_USAGE_VERTEX_BUFFER_BIT
		 * Meta4 : MTLBuffer
		 */
		VERTEX_ATTIRBUTE_BUFFER = 1 << 0,
		/**
		 * @brief 
		 * 
		 * D3D12 : D3D12_INDEX_BUFFER_VIEW
		 * Vulkan : VK_BUFFER_USAGE_INDEX_BUFFER_BIT (VkBuffer)
		 * Metal4 : MTLBuffer
		 */
		INDEX_BUFFER = 1 << 1,

		// Shader visible resource

		/**
		 * @brief Uniform buffer (OpenGL and Vulkan terminology) = Constant buffer (D3D12 terminology)
		 * 
		 * D3D12 : CBV 256-byte aligned, read-only, up to 64KB (stored in constant registers). Different layout rules than C, see : https://maraneshi.github.io/HLSL-ConstantBufferLayoutVisualizer/
		 * Vulkan : VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT (VkBuffer)
		 * Metal4 : MTLBuffer
		 */
		UNIFORM_CONSTANT_BUFFER = 1 << 2,
		/**
		 * @brief
	     *
		 * D3D12 HLSL Buffer<X>
		 */
		BUFFER = 1 << 3,
		/**
		 * @brief C-like struct layout
		 * 
		 * D3D12 : StructuredBuffer<T>
		 * Vulkan : SSBO
		 * Metal4 : device T*
		 */
		STRUCTURED_BUFFER = 1 << 4,
		/**
		 * @brief 
		 * 
		 * D3D12 : HLSL ByteAddressBuffer
		 */
		RAW_BUFFER = 1 << 5,
		// Let's omit STREAM_OUTPUT (transform feedback) for now as it is quite old

		// Indirect arguments

		INDIRECT_DRAW_ARGS = 1 << 6,
		INDIRECT_DISPATCH_ARGS = 1 << 7,

		// Raytracing

		/**
		 * @brief TLAS/BLAS/CLAS or temporary scratch buffer for acceleration structure build
		 */
		RAYTRACING_ACCELERATION_STRUCTURE = 1 << 8,
		/**
		 * @brief Raytracing SBT
		 * 
		 * D3D12 : D3D12_RAYTRACING_SHADER_TABLE
		 * Vulkan : VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR
		 * Metal4 : ?
		 */
		RAYTRACING_SHADER_BINDING_TABLE = 1 << 9,
		// Maybe add opacity micromap
		// Maybe add query readback

		// Special usages

		ALLOW_UNORDERED_ACCESS_VIEW = 1 << 10,
		TRANSFER_SOURCE = 1 << 11,
		TRANSFER_DESTINATIOn = 1 << 12,
	};

	/**
	 * D3D12 : D3D12_RESOURCE_DESC or CD3DX12_RESOURCE_DESC (and D3D12_RESOURCE_DESC1 and CD3DX12_RESOURCE_DESC1)
	 */
	class EARENDIL_API BufferCreationDesc : public BaseCreationDesc
	{
	public:
		static inline Earendil::Guid ResourceTypeID{ "Buffer" };
		static inline ResourceKind Kind{ ResourceKind::BUFFER };

		std::size_t SizeInBytes;
		std::underlying_type_t<BufferUsageFlags> UsageMask;

	public:
		BufferCreationDesc([[maybe_unused]] std::string ResourceDebugName) noexcept;
		BufferCreationDesc([[maybe_unused]] std::string ResourceDebugName, std::size_t BufferSizeInBytes, std::underlying_type_t<BufferUsageFlags> UsageMask = std::to_underlying(BufferUsageFlags::BUFFER)) noexcept;
	};

	static_assert(ResourceDescConcept<BufferCreationDesc>);

	using BufferHandle = TypedResourceHandle<BufferCreationDesc>;
}

// Global namespace
ENUM_BITFLAG_OPERATORS(Earendil::Graphics::Resources::BufferUsageFlags)

static_assert(Earendil::BitFlag<Earendil::Graphics::Resources::BufferUsageFlags>);

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_BUFFER_H