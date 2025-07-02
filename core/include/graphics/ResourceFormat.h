#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCE_FORMAT_H
#define EARENDIL_CORE_GRAPHICS_RESOURCE_FORMAT_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <string_view> // std::string_view
#include <cstddef> // std::int8_t
#include <optional> // std::optional

namespace Earendil::Graphics
{
	/**
	 * @brief A lightweight enum that represent a resource format (for a texture, render target, SRV or buffer).
	 * Acts as a key in the resource format map of the IGraphicsService instance.
	 *
	 * D3D : DXGI_FORMAT
	 * Vulkan : VkFormat
	 * Metal : MTLPixelFormat
	 * OpenGL : GLenum like GL_RED, GL_RGBA with GL_INT/GL_FLOAT...
	 * AGC : Agc::Core::TypedFormat
	 */
	enum class ResourceFormat
	{
		R8,
		R8G8,
		R16,
		BGRA4,
		/**
		 * @brief 32 bits per channel (64 bits total per pixel). 2 components : RG.
		 * D3D : DXGI_FORMAT_R32G32_X
		 * Vulkan : VK_FORMAT_R32G32_X
		 */
		R32G32,
		/**
		 * @brief 16 bits per channel (64 bits total per pixel). 3 components : RGB.
		 * D3D : DXGI_FORMAT_R16G16B16_X
		 * Vulkan : VK_FORMAT_R16G16B16_X
		 */
		R16G16B16,
		/**
		 * @brief 16 bits per channel (64 bits total per pixel). 4 components : RGBA.
		 * D3D : DXGI_FORMAT_R16G16B16A16_X
		 * Vulkan : VK_FORMAT_R16G16B16A16_X
		 */
		R16G16B16A16,
		/**
		 * @brief 32 bits per channel (96 bits total per pixel). 3 components : RGB.
		 * D3D : DXGI_FORMAT_R32G32B32_X
		 * Vulkan : VK_FORMAT_R32G32B32_X
		 */
		R32G32B32,
		/**
		 * @brief 32 bits per channel (128 bits total per pixel). 4 components : RGBA.
		 * D3D : DXGI_FORMAT_R32G32B32A32_X
		 * Vulkan : VK_FORMAT_R32G32B32A32_X
		 */
		R32G32B32A32,
		NUM
	};

	/**
	 * @brief Flags that represent different value types supported by a specific format.
	 * INT = integer
	 * FLOAT = floating-point
	 * NORM = normalized integer (fixed-point [-1.0 ; 1.0])
	 * 
	 * S/U prefixes : Signed or Unsigned (mutually exclusive)
	 * 
	 * 
	 * See : https://learn.microsoft.com/en-us/windows/win32/direct3d10/d3d10-graphics-programming-guide-resources-data-conversion
	 */
	enum class ValueTypeFlags : std::uint8_t
	{
		UINT = 1,
		SINT = 1 << 1,
		UNORM = 1 << 2,
		SNORM = 1 << 3,
		FLOAT = 1 << 4,
		DEPTH = 1 << 5,
		STENCIL = 1 << 6,
		// Specific flag for typeless variants
		TYPELESS = 1 << 7,

		/**
		 * @brief All integer values (signed and unsigned).
		 */
		INT_ALL = UINT | SINT,
		/**
		 * @brief All normalized integer values (signed and unsigned).
		 */
		NORM_ALL = UNORM | SNORM,
		/**
		 * @brief All numeric values (integers, normalized integers and float).
		 */
		NUMERIC_ALL = INT_ALL | NORM_ALL | FLOAT,
		/**
		 * @brief Depth+stencil.
		 */
		DEPTH_STENCIL = DEPTH | STENCIL,

		MAX,
	};

	/**
	 * @brief
	 *
	 * D3D : D3D12_FORMAT_SUPPORT2 and D3D12_FORMAT_SUPPORT1 (no D3D12_FORMAT_SUPPORT)
	 */
	enum class ResourceFormatUsageFlags
	{
		FORMAT_UNSUPPORTED = 0,
		TEXTURE_1D = 1,
		TEXTURE_2D = 1 << 1,
		TEXTURE_3D = 1 << 2,
		TEXTURE_CUBE = 1 << 3,
		RENDER_TARGET = 1 << 4,
		DEPTH_STENCIL_TARGET = 1 << 5,
		MULTISAMPLE_RENDER_TARGET = 1 << 6,
		MULTISAMPLE_RESOLVE = 1 << 7,
		/**
		 * @brief Mip-mapping is supported for this resource.
		 * D3D : D3D12_FORMAT_SUPPORT1_MIP
		 */
		TEXTURE_MIPMAPPING = 1 << 8,
		TEXTURE_OP_LOAD = 1 << 9, // Supported shader operations
		TEXTURE_OP_SAMPLE = 1 << 10,
		TEXTURE_OP_SAMPLE_CMP = 1 << 11,
		TEXTURE_OP_GATHER = 1 << 12,
		/*
		
		TODO : add
	Buffer
	VertexBuffer
	IndexBuffer
	BufferLoad
	BufferStore
	BufferAtomics
		
		*/
		/**
		 * @brief
		 * D3D : D3D12_FORMAT_SUPPORT1_TYPED_UNORDERED_ACCESS_VIEW and D3D12_FORMAT_SUPPORT2_UAV_ATOMIC_ADD, D3D12_FORMAT_SUPPORT2_UAV_ATOMIC_BITWISE_OPS, D3D12_FORMAT_SUPPORT2_UAV_ATOMIC_COMPARE_STORE_OR_COMPARE_EXCHANGE, D3D12_FORMAT_SUPPORT2_UAV_ATOMIC_EXCHANGE, D3D12_FORMAT_SUPPORT2_UAV_ATOMIC_SIGNED_MIN_OR_MAX, D3D12_FORMAT_SUPPORT2_UAV_ATOMIC_UNSIGNED_MIN_OR_MAX
		 */
		TEXTURE_OP_ATOMIC = 1 << 13,
		UAV = 1 << 14,
		UAV_OP_TYPED_LOAD = 1 << 15,
		UAV_OP_TYPED_STORE = 1 << 16,
		TILED = 1 << 17,

		TEXTURE_ALL = TEXTURE_1D | TEXTURE_2D | TEXTURE_3D | TEXTURE_CUBE,

		MAX
	};


	struct EARENDIL_API ResourceFormatInfo
	{
	public:
		/**
		 * @brief This struct stores platform and API-specific data for a single resource format.
		 */
		struct SupportInfo
		{
		public:
			// API-specific fields
			std::uint8_t BytesPerBlock;
			std::uint8_t BlockSizeX;
			std::uint8_t BlockSizeY;
			std::uint8_t BlockSizeZ;
			bool IsForcedSRGB;
			ResourceFormatUsageFlags SupportedUsages;
			/**
			 * This is the value of the API-specific enum, to be cast to the appropriate type
			 */
			std::uint32_t PlatformAPIFormat;
		};
	public:

		constexpr ResourceFormatInfo() = default;
		constexpr ResourceFormatInfo(ResourceFormat CorrespondingEnum, std::string_view Name, std::uint8_t NumComponents, ValueTypeFlags TypeCompatibility);

		/**
		 * @brief This function allows to test if the resource format is supported on this platform, with this Graphics Abstraction Layer.
		 * @return true if SupportedUsages isn't ResourceFormatUsageFlags::FORMAT_UNSUPPORTED, false otherwise.
		 */
		[[nodiscard]] bool IsSupported() const;

		[[nodiscard]] constexpr ResourceFormat GetResourceFormat() const;
		[[nodiscard]] constexpr const std::string_view GetName() const;
		/**
		 * @brief Getter for the number of components of the format. RGBA = 4 components.
		 * This is not in SupportInfo as it shouldn't change per platform or per-API.
		 * @return The number of components/channels.
		 */
		[[nodiscard]] constexpr std::uint8_t GetNumComponents() const;
		[[nodiscard]] constexpr ValueTypeFlags GetValueType() const;

		[[nodiscard]] const std::optional<const SupportInfo>& GetSupportInfo() const;
		void SetSupportInfo(const SupportInfo& SupportInfo);
		/**
		 * @brief Use this to set the format as unsupported or unknown support.
		 */
		void ResetSupportInfo();
		
	private:
			// Common fields, that do not change based on the actual IGraphicsService implementation. Initialized in IGraphicsDevice constructor.
			
			/**
			 * @brief The format enum key, associated with this format info.
			 */
			ResourceFormat FormatEnum{ ResourceFormat::NUM };
			/**
			 * @brief String representation of the format's name.
			 * 
			 * TODO : maybe don't include this in release builds
			 */
			std::string_view Name;
			
			/**
			 * @brief The number of components per pixel/element.
			 */
			std::uint8_t NumComponents{ 0 };

			/**
			 * The type of values stored by this format (floats/integers/normalized/depth+stencil/typeless).
			 */
			ValueTypeFlags TypeCompatibility{ ValueTypeFlags::MAX };

			// Runtime per-API fields, can be set using SetSupportInfo and reset with ResetSupportInfo to indicate lack of support in a specific IGraphicsService implementation.
			std::optional<SupportInfo> RuntimeAPIInfo;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCE_FORMAT_H