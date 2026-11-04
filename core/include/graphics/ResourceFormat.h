#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCE_FORMAT_H
#define EARENDIL_CORE_GRAPHICS_RESOURCE_FORMAT_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Bitflag.h> // ENUM_BITFLAG_OPERATORS
#include <common/Asserts.h> // ASSERT

#include <string_view> // std::string_view
#include <cstdint> // std::int8_t, std::uint8_t, std::uint16_t, std::uint32_t, std::size_t
#include <optional> // std::optional
#include <type_traits> // std::underlying_type_t, std::make_unsigned
#include <map> // std::map
#include <bit> // std::popcount
#include <utility> // std::to_underlying

namespace Earendil::Graphics
{
    /**
	 * @brief A lightweight enum that represent a resource format layout (for a texture, render target, SRV or buffer).
     * No type information (float/int, depth/stencil, signed/unsigned, sRGB).
	 * Acts as a key in the resource format map of the IGraphicsService instance.
	 *
	 * D3D : DXGI_FORMAT
	 * Vulkan : VkFormat
	 * Metal : MTLPixelFormat
	 * OpenGL : GLenum like GL_RED, GL_RGBA with GL_INT/GL_FLOAT...
	 * AGC : Agc::Core::TypedFormat
     * WebGPU : GPUTextureFormat https://gpuweb.github.io/gpuweb/#enumdef-gputextureformat
	 */
    enum class ResourceFormatLayout : std::uint8_t
    {
        /**
		 * VULKAN :
		 *       VK_FORMAT_R4G4_UNORM_PACK8 : UNORM
		 */
        R4G4,
        /**
         * VULKAN :
         *       VK_FORMAT_R4G4B4A4_UNORM_PACK16 : UNORM
         */
        R4G4B4A4,
        /**
         * VULKAN :
         *       VK_FORMAT_B4G4R4A4_UNORM_PACK16 : UNORM
         * DXGI :
         *       DXGI_FORMAT_B4G4R4A4_UNORM : UNORM
         */
        B4G4R4A4,
        /**
         * VULKAN :
         *       VK_FORMAT_R5G6B5_UNORM_PACK16 : UNORM
         */
        R5G6B5,
        /**
         * VULKAN :
         *       VK_FORMAT_B5G6R5_UNORM_PACK16 : UNORM
         * DXGI :
         *       DXGI_FORMAT_B5G6R5_UNORM : UNORM
         */
        B5G6R5,
        /**
         * VULKAN :
         *       VK_FORMAT_R5G5B5A1_UNORM_PACK16 : UNORM
         */
        R5G5B5A1,
        /**
         * VULKAN :
         *       VK_FORMAT_B5G5R5A1_UNORM_PACK16 : UNORM
         * DXGI :
         *       DXGI_FORMAT_B5G5R5A1_UNORM : UNORM
         */
        B5G5R5A1,
        /**
         * VULKAN :
         *       VK_FORMAT_A1R5G5B5_UNORM_PACK16 : UNORM
         */
        A1R5G5B5,
        /**
         * VULKAN :
         *       VK_FORMAT_R8_UNORM : SNORM, SRGB, UNORM, UINT, SINT
         *       VK_FORMAT_R8_SNORM : SNORM
         *       VK_FORMAT_R8_UINT : UINT
         *       VK_FORMAT_R8_SINT : SINT
         *       VK_FORMAT_R8_SRGB : SRGB
         * DXGI :
         *       DXGI_FORMAT_R8_TYPELESS : UNORM, SNORM, UINT, SINT
         *       DXGI_FORMAT_R8_UNORM : UNORM
         *       DXGI_FORMAT_R8_UINT : UINT
         *       DXGI_FORMAT_R8_SNORM : SNORM
         *       DXGI_FORMAT_R8_SINT : SINT
         */
        R8,
        /**
         * VULKAN :
         *       VK_FORMAT_R8G8_UNORM : SNORM, SRGB, UNORM, UINT, SINT
         *       VK_FORMAT_R8G8_SNORM : SNORM
         *       VK_FORMAT_R8G8_UINT : UINT
         *       VK_FORMAT_R8G8_SINT : SINT
         *       VK_FORMAT_R8G8_SRGB : SRGB
         * DXGI :
         *       DXGI_FORMAT_R8G8_TYPELESS : UNORM, SNORM, UINT, SINT
         *       DXGI_FORMAT_R8G8_UNORM : UNORM
         *       DXGI_FORMAT_R8G8_UINT : UINT
         *       DXGI_FORMAT_R8G8_SNORM : SNORM
         *       DXGI_FORMAT_R8G8_SINT : SINT
         */
        R8G8,
        /**
         * VULKAN :
         *       VK_FORMAT_R8G8B8_UNORM : SNORM, SRGB, UNORM, UINT, SINT
         *       VK_FORMAT_R8G8B8_SNORM : SNORM
         *       VK_FORMAT_R8G8B8_UINT : UINT
         *       VK_FORMAT_R8G8B8_SINT : SINT
         *       VK_FORMAT_R8G8B8_SRGB : SRGB
         */
        R8G8B8,
        /**
         * VULKAN :
         *       VK_FORMAT_B8G8R8_UNORM : SNORM, SRGB, UNORM, UINT, SINT
         *       VK_FORMAT_B8G8R8_SNORM : SNORM
         *       VK_FORMAT_B8G8R8_UINT : UINT
         *       VK_FORMAT_B8G8R8_SINT : SINT
         *       VK_FORMAT_B8G8R8_SRGB : SRGB
         */
        B8G8R8,
        /**
         * VULKAN :
         *       VK_FORMAT_R8G8B8A8_UNORM : SNORM, SRGB, UNORM, UINT, SINT
         *       VK_FORMAT_R8G8B8A8_SNORM : SNORM
         *       VK_FORMAT_R8G8B8A8_UINT : UINT
         *       VK_FORMAT_R8G8B8A8_SINT : SINT
         *       VK_FORMAT_R8G8B8A8_SRGB : SRGB
         * DXGI :
         *       DXGI_FORMAT_R8G8B8A8_TYPELESS : SNORM, SRGB, UNORM, UINT, SINT
         *       DXGI_FORMAT_R8G8B8A8_UNORM : UNORM
         *       DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : UNORM, SRGB
         *       DXGI_FORMAT_R8G8B8A8_UINT : UINT
         *       DXGI_FORMAT_R8G8B8A8_SNORM : SNORM
         *       DXGI_FORMAT_R8G8B8A8_SINT : SINT
         */
        R8G8B8A8,
        /**
         * VULKAN :
         *       VK_FORMAT_B8G8R8A8_UNORM : SNORM, SRGB, UNORM, UINT, SINT
         *       VK_FORMAT_B8G8R8A8_SNORM : SNORM
         *       VK_FORMAT_B8G8R8A8_UINT : UINT
         *       VK_FORMAT_B8G8R8A8_SINT : SINT
         *       VK_FORMAT_B8G8R8A8_SRGB : SRGB
         * DXGI :
         *       DXGI_FORMAT_B8G8R8A8_UNORM : UNORM, SRGB
         *       DXGI_FORMAT_B8G8R8A8_TYPELESS : UNKNOWN
         *       DXGI_FORMAT_B8G8R8A8_UNORM_SRGB : UNORM, SRGB
         */
        B8G8R8A8,
        /**
         * VULKAN :
         *       VK_FORMAT_A8B8G8R8_UNORM_PACK32 : SNORM, SRGB, UNORM, UINT, SINT
         *       VK_FORMAT_A8B8G8R8_SNORM_PACK32 : SNORM
         *       VK_FORMAT_A8B8G8R8_UINT_PACK32 : UINT
         *       VK_FORMAT_A8B8G8R8_SINT_PACK32 : SINT
         *       VK_FORMAT_A8B8G8R8_SRGB_PACK32 : SRGB
         */
        A8B8G8R8,
        /**
         * VULKAN :
         *       VK_FORMAT_A2R10G10B10_UNORM_PACK32 : UNORM, SNORM, UINT, SINT
         *       VK_FORMAT_A2R10G10B10_SNORM_PACK32 : SNORM
         *       VK_FORMAT_A2R10G10B10_UINT_PACK32 : UINT
         *       VK_FORMAT_A2R10G10B10_SINT_PACK32 : SINT
         */
        A2R10G10B10,
        /**
         * VULKAN :
         *       VK_FORMAT_A2B10G10R10_UNORM_PACK32 : UNORM, SNORM, UINT, SINT
         *       VK_FORMAT_A2B10G10R10_SNORM_PACK32 : SNORM
         *       VK_FORMAT_A2B10G10R10_UINT_PACK32 : UINT
         *       VK_FORMAT_A2B10G10R10_SINT_PACK32 : SINT
         */
        A2B10G10R10,
        /**
         * VULKAN :
         *       VK_FORMAT_R16_UNORM : SNORM, UNORM, SFLOAT, UINT, SINT
         *       VK_FORMAT_R16_SNORM : SNORM
         *       VK_FORMAT_R16_UINT : UINT
         *       VK_FORMAT_R16_SINT : SINT
         *       VK_FORMAT_R16_SFLOAT : SFLOAT
         * DXGI :
         *       DXGI_FORMAT_R16_TYPELESS : SNORM, UNORM, SFLOAT, UINT, SINT
         *       DXGI_FORMAT_R16_FLOAT : SFLOAT
         *       DXGI_FORMAT_R16_UNORM : UNORM
         *       DXGI_FORMAT_R16_UINT : UINT
         *       DXGI_FORMAT_R16_SNORM : SNORM
         *       DXGI_FORMAT_R16_SINT : SINT
         */
        R16,
        /**
         * VULKAN :
         *       VK_FORMAT_R16G16_UNORM : SNORM, UNORM, SFLOAT, UINT, SINT
         *       VK_FORMAT_R16G16_SNORM : SNORM
         *       VK_FORMAT_R16G16_UINT : UINT
         *       VK_FORMAT_R16G16_SINT : SINT
         *       VK_FORMAT_R16G16_SFLOAT : SFLOAT
         * DXGI :
         *       DXGI_FORMAT_R16G16_TYPELESS : SNORM, UNORM, SFLOAT, UINT, SINT
         *       DXGI_FORMAT_R16G16_FLOAT : SFLOAT
         *       DXGI_FORMAT_R16G16_UNORM : UNORM
         *       DXGI_FORMAT_R16G16_UINT : UINT
         *       DXGI_FORMAT_R16G16_SNORM : SNORM
         *       DXGI_FORMAT_R16G16_SINT : SINT
         */
        R16G16,
        /**
         * VULKAN :
         *       VK_FORMAT_R16G16B16_UNORM : SNORM, UNORM, SFLOAT, UINT, SINT
         *       VK_FORMAT_R16G16B16_SNORM : SNORM
         *       VK_FORMAT_R16G16B16_UINT : UINT
         *       VK_FORMAT_R16G16B16_SINT : SINT
         *       VK_FORMAT_R16G16B16_SFLOAT : SFLOAT
         */
        R16G16B16,
        /**
         * VULKAN :
         *       VK_FORMAT_R16G16B16A16_UNORM : SNORM, UNORM, SFLOAT, UINT, SINT
         *       VK_FORMAT_R16G16B16A16_SNORM : SNORM
         *       VK_FORMAT_R16G16B16A16_UINT : UINT
         *       VK_FORMAT_R16G16B16A16_SINT : SINT
         *       VK_FORMAT_R16G16B16A16_SFLOAT : SFLOAT
         * DXGI :
         *       DXGI_FORMAT_R16G16B16A16_TYPELESS : SNORM, UNORM, SFLOAT, UINT, SINT
         *       DXGI_FORMAT_R16G16B16A16_FLOAT : SFLOAT
         *       DXGI_FORMAT_R16G16B16A16_UNORM : UNORM
         *       DXGI_FORMAT_R16G16B16A16_UINT : UINT
         *       DXGI_FORMAT_R16G16B16A16_SNORM : SNORM
         *       DXGI_FORMAT_R16G16B16A16_SINT : SINT
         */
        R16G16B16A16,
        /**
         * VULKAN :
         *       VK_FORMAT_R32_UINT : SFLOAT, UINT, SINT
         *       VK_FORMAT_R32_SINT : SINT
         *       VK_FORMAT_R32_SFLOAT : SFLOAT
         * DXGI :
         *       DXGI_FORMAT_R32_TYPELESS : SFLOAT, UINT, SINT
         *       DXGI_FORMAT_R32_FLOAT : SFLOAT
         *       DXGI_FORMAT_R32_UINT : UINT
         *       DXGI_FORMAT_R32_SINT : SINT
         */
        R32,
        /**
         * VULKAN :
         *       VK_FORMAT_R32G32_UINT : SFLOAT, UINT, SINT
         *       VK_FORMAT_R32G32_SINT : SINT
         *       VK_FORMAT_R32G32_SFLOAT : SFLOAT
         * DXGI :
         *       DXGI_FORMAT_R32G32_TYPELESS : SFLOAT, UINT, SINT
         *       DXGI_FORMAT_R32G32_FLOAT : SFLOAT
         *       DXGI_FORMAT_R32G32_UINT : UINT
         *       DXGI_FORMAT_R32G32_SINT : SINT
         */
        R32G32,
        /**
         * VULKAN :
         *       VK_FORMAT_R32G32B32_UINT : SFLOAT, UINT, SINT
         *       VK_FORMAT_R32G32B32_SINT : SINT
         *       VK_FORMAT_R32G32B32_SFLOAT : SFLOAT
         * DXGI :
         *       DXGI_FORMAT_R32G32B32_TYPELESS : SFLOAT, UINT, SINT
         *       DXGI_FORMAT_R32G32B32_FLOAT : SFLOAT
         *       DXGI_FORMAT_R32G32B32_UINT : UINT
         *       DXGI_FORMAT_R32G32B32_SINT : SINT
         */
        R32G32B32,
        /**
         * VULKAN :
         *       VK_FORMAT_R32G32B32A32_UINT : SFLOAT, UINT, SINT
         *       VK_FORMAT_R32G32B32A32_SINT : SINT
         *       VK_FORMAT_R32G32B32A32_SFLOAT : SFLOAT
         * DXGI :
         *       DXGI_FORMAT_R32G32B32A32_TYPELESS : SFLOAT, UINT, SINT
         *       DXGI_FORMAT_R32G32B32A32_FLOAT : SFLOAT
         *       DXGI_FORMAT_R32G32B32A32_UINT : UINT
         *       DXGI_FORMAT_R32G32B32A32_SINT : SINT
         */
        R32G32B32A32,
        /**
         * VULKAN :
         *       VK_FORMAT_R64_UINT : SFLOAT, UINT, SINT
         *       VK_FORMAT_R64_SINT : SINT
         *       VK_FORMAT_R64_SFLOAT : SFLOAT
         */
        R64,
        /**
         * VULKAN :
         *       VK_FORMAT_R64G64_UINT : SFLOAT, UINT, SINT
         *       VK_FORMAT_R64G64_SINT : SINT
         *       VK_FORMAT_R64G64_SFLOAT : SFLOAT
         */
        R64G64,
        /**
         * VULKAN :
         *       VK_FORMAT_R64G64B64_UINT : SFLOAT, UINT, SINT
         *       VK_FORMAT_R64G64B64_SINT : SINT
         *       VK_FORMAT_R64G64B64_SFLOAT : SFLOAT
         */
        R64G64B64,
        /**
         * VULKAN :
         *       VK_FORMAT_R64G64B64A64_UINT : SFLOAT, UINT, SINT
         *       VK_FORMAT_R64G64B64A64_SINT : SINT
         *       VK_FORMAT_R64G64B64A64_SFLOAT : SFLOAT
         */
        R64G64B64A64,
        /**
         * VULKAN :
         *       VK_FORMAT_B10G11R11_UFLOAT_PACK32 : UFLOAT
         */
        B10G11R11,
        /**
         * VULKAN :
         *       VK_FORMAT_E5B9G9R9_UFLOAT_PACK32 : UFLOAT
         */
        E5B9G9R9,
        /**
         * VULKAN :
         *       VK_FORMAT_D16_UNORM : UNORM
         * DXGI :
         *       DXGI_FORMAT_D16_UNORM : UNORM
         */
        D16,
        /**
         * VULKAN :
         *       VK_FORMAT_X8_D24_UNORM_PACK32 : UNORM
         */
        X8_D24,
        /**
         * VULKAN :
         *       VK_FORMAT_D32_SFLOAT : SFLOAT
         * DXGI :
         *       DXGI_FORMAT_D32_FLOAT : SFLOAT
         */
        D32,
        /**
         * VULKAN :
         *       VK_FORMAT_S8_UINT : UINT
         */
        S8,
        /**
         * VULKAN :
         *       VK_FORMAT_D16_UNORM_S8_UINT : UNORM, UINT
         */
        D16_S8,
        /**
         * VULKAN :
         *       VK_FORMAT_D24_UNORM_S8_UINT : UNORM, UINT
         */
        D24_S8,
        /**
         * VULKAN :
         *       VK_FORMAT_D32_SFLOAT_S8_UINT : SFLOAT, UINT
         */
        D32_S8,
        /**
         * VULKAN :
         *       VK_FORMAT_BC1_RGB_UNORM_BLOCK : UNORM, SRGB
         *       VK_FORMAT_BC1_RGB_SRGB_BLOCK : SRGB
         *       Compressed format (packed)
         */
        BC1_RGB,
        /**
         * VULKAN :
         *       VK_FORMAT_BC1_RGBA_UNORM_BLOCK : UNORM, SRGB
         *       VK_FORMAT_BC1_RGBA_SRGB_BLOCK : SRGB
         *       Compressed format (packed)
		 * DXGI :
		 *       DXGI_FORMAT_BC1_TYPELESS : UNORM, SRGB
		 *       DXGI_FORMAT_BC1_UNORM : UNORM
		 *       DXGI_FORMAT_BC1_UNORM_SRGB : UNORM, SRGB
         */
        BC1_RGBA,
        /**
         * VULKAN :
         *       VK_FORMAT_BC2_UNORM_BLOCK : UNORM, SRGB
         *       VK_FORMAT_BC2_SRGB_BLOCK : SRGB
         *       Compressed format (packed)
         * DXGI :
         *       DXGI_FORMAT_BC2_TYPELESS : UNORM, SRGB
         *       DXGI_FORMAT_BC2_UNORM : UNORM
         *       DXGI_FORMAT_BC2_UNORM_SRGB : UNORM, SRGB
         */
        BC2,
        /**
         * VULKAN :
         *       VK_FORMAT_BC3_UNORM_BLOCK : UNORM, SRGB
         *       VK_FORMAT_BC3_SRGB_BLOCK : SRGB
         *       Compressed format (packed)
         * DXGI :
         *       DXGI_FORMAT_BC3_TYPELESS : UNORM, SRGB
         *       DXGI_FORMAT_BC3_UNORM : UNORM
         *       DXGI_FORMAT_BC3_UNORM_SRGB : UNORM, SRGB
         */
        BC3,
        /**
         * VULKAN :
         *       VK_FORMAT_BC4_UNORM_BLOCK : UNORM, SNORM
         *       VK_FORMAT_BC4_SNORM_BLOCK : SNORM
         *       Compressed format (packed)
         * DXGI :
         *       DXGI_FORMAT_BC4_TYPELESS : UNORM, SNORM
         *       DXGI_FORMAT_BC4_UNORM : UNORM
         *       DXGI_FORMAT_BC4_SNORM : SNORM
         */
        BC4,
        /**
         * VULKAN :
         *       VK_FORMAT_BC5_UNORM_BLOCK : UNORM, SNORM
         *       VK_FORMAT_BC5_SNORM_BLOCK : SNORM
         *       Compressed format (packed)
         * DXGI :
         *       DXGI_FORMAT_BC5_TYPELESS : UNORM, SNORM
         *       DXGI_FORMAT_BC5_UNORM : UNORM
         *       DXGI_FORMAT_BC5_SNORM : SNORM
         */
        BC5,
        /**
         * VULKAN :
         *       VK_FORMAT_BC6H_UFLOAT_BLOCK : SFLOAT, UFLOAT
         *       VK_FORMAT_BC6H_SFLOAT_BLOCK : SFLOAT
         *       Compressed format (packed)
         * DXGI :
         *       DXGI_FORMAT_BC6H_TYPELESS : UNKNOWN
         */
        BC6H,
        /**
         * VULKAN :
         *       VK_FORMAT_BC7_UNORM_BLOCK : UNORM, SRGB
         *       VK_FORMAT_BC7_SRGB_BLOCK : SRGB
         *       Compressed format (packed)
         * DXGI :
         *       DXGI_FORMAT_BC7_TYPELESS : UNORM, SRGB
         *       DXGI_FORMAT_BC7_UNORM : UNORM
         *       DXGI_FORMAT_BC7_UNORM_SRGB : UNORM, SRGB
         */
        BC7,
        /**
         * VULKAN :
         *       VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK : UNORM, SRGB
         *       VK_FORMAT_ETC2_R8G8B8_SRGB_BLOCK : SRGB
         *       Compressed format (packed)
         */
        ETC2_R8G8B8,
        /**
         * VULKAN :
         *       VK_FORMAT_ETC2_R8G8B8A1_UNORM_BLOCK : UNORM, SRGB
         *       VK_FORMAT_ETC2_R8G8B8A1_SRGB_BLOCK : SRGB
         *       Compressed format (packed)
         */
        ETC2_R8G8B8A1,
        /**
         * VULKAN :
         *       VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK : UNORM, SRGB
         *       VK_FORMAT_ETC2_R8G8B8A8_SRGB_BLOCK : SRGB
         *       Compressed format (packed)
         */
        ETC2_R8G8B8A8,
        /**
         * VULKAN :
         *       VK_FORMAT_EAC_R11_UNORM_BLOCK : UNORM, SNORM
         *       VK_FORMAT_EAC_R11_SNORM_BLOCK : SNORM
         *       Compressed format (packed)
         */
        EAC_R11,
        /**
         * VULKAN :
         *       VK_FORMAT_EAC_R11G11_UNORM_BLOCK : UNORM, SNORM
         *       VK_FORMAT_EAC_R11G11_SNORM_BLOCK : SNORM
         *       Compressed format (packed)
         */
        EAC_R11G11,
        /**
         * VULKAN :
         *       VK_FORMAT_ASTC_4x4_UNORM_BLOCK : UNORM, SFLOAT, SRGB
         *       VK_FORMAT_ASTC_4x4_SRGB_BLOCK : SRGB
         *       VK_FORMAT_ASTC_4x4_SFLOAT_BLOCK : SFLOAT
         *       Compressed format (packed)
         */
        ASTC_4x4,
        /**
         * VULKAN :
         *       VK_FORMAT_ASTC_5x4_UNORM_BLOCK : UNORM, SFLOAT, SRGB
         *       VK_FORMAT_ASTC_5x4_SRGB_BLOCK : SRGB
         *       VK_FORMAT_ASTC_5x4_SFLOAT_BLOCK : SFLOAT
         *       Compressed format (packed)
         */
        ASTC_5x4,
        /**
         * VULKAN :
         *       VK_FORMAT_ASTC_5x5_UNORM_BLOCK : UNORM, SFLOAT, SRGB
         *       VK_FORMAT_ASTC_5x5_SRGB_BLOCK : SRGB
         *       VK_FORMAT_ASTC_5x5_SFLOAT_BLOCK : SFLOAT
         *       Compressed format (packed)
         */
        ASTC_5x5,
        /**
         * VULKAN :
         *       VK_FORMAT_ASTC_6x5_UNORM_BLOCK : UNORM, SFLOAT, SRGB
         *       VK_FORMAT_ASTC_6x5_SRGB_BLOCK : SRGB
         *       VK_FORMAT_ASTC_6x5_SFLOAT_BLOCK : SFLOAT
         *       Compressed format (packed)
         */
        ASTC_6x5,
        /**
         * VULKAN :
         *       VK_FORMAT_ASTC_6x6_UNORM_BLOCK : UNORM, SFLOAT, SRGB
         *       VK_FORMAT_ASTC_6x6_SRGB_BLOCK : SRGB
         *       VK_FORMAT_ASTC_6x6_SFLOAT_BLOCK : SFLOAT
         *       Compressed format (packed)
         */
        ASTC_6x6,
        /**
         * VULKAN :
         *       VK_FORMAT_ASTC_8x5_UNORM_BLOCK : UNORM, SFLOAT, SRGB
         *       VK_FORMAT_ASTC_8x5_SRGB_BLOCK : SRGB
         *       VK_FORMAT_ASTC_8x5_SFLOAT_BLOCK : SFLOAT
         *       Compressed format (packed)
         */
        ASTC_8x5,
        /**
         * VULKAN :
         *       VK_FORMAT_ASTC_8x6_UNORM_BLOCK : UNORM, SFLOAT, SRGB
         *       VK_FORMAT_ASTC_8x6_SRGB_BLOCK : SRGB
         *       VK_FORMAT_ASTC_8x6_SFLOAT_BLOCK : SFLOAT
         *       Compressed format (packed)
         */
        ASTC_8x6,
        /**
         * VULKAN :
         *       VK_FORMAT_ASTC_8x8_UNORM_BLOCK : UNORM, SFLOAT, SRGB
         *       VK_FORMAT_ASTC_8x8_SRGB_BLOCK : SRGB
         *       VK_FORMAT_ASTC_8x8_SFLOAT_BLOCK : SFLOAT
         *       Compressed format (packed)
         */
        ASTC_8x8,
        /**
         * VULKAN :
         *       VK_FORMAT_ASTC_10x5_UNORM_BLOCK : UNORM, SFLOAT, SRGB
         *       VK_FORMAT_ASTC_10x5_SRGB_BLOCK : SRGB
         *       VK_FORMAT_ASTC_10x5_SFLOAT_BLOCK : SFLOAT
         *       Compressed format (packed)
         */
        ASTC_10x5,
        /**
         * VULKAN :
         *       VK_FORMAT_ASTC_10x6_UNORM_BLOCK : UNORM, SFLOAT, SRGB
         *       VK_FORMAT_ASTC_10x6_SRGB_BLOCK : SRGB
         *       VK_FORMAT_ASTC_10x6_SFLOAT_BLOCK : SFLOAT
         *       Compressed format (packed)
         */
        ASTC_10x6,
        /**
         * VULKAN :
         *       VK_FORMAT_ASTC_10x8_UNORM_BLOCK : UNORM, SFLOAT, SRGB
         *       VK_FORMAT_ASTC_10x8_SRGB_BLOCK : SRGB
         *       VK_FORMAT_ASTC_10x8_SFLOAT_BLOCK : SFLOAT
         *       Compressed format (packed)
         */
        ASTC_10x8,
        /**
         * VULKAN :
         *       VK_FORMAT_ASTC_10x10_UNORM_BLOCK : UNORM, SFLOAT, SRGB
         *       VK_FORMAT_ASTC_10x10_SRGB_BLOCK : SRGB
         *       VK_FORMAT_ASTC_10x10_SFLOAT_BLOCK : SFLOAT
         *       Compressed format (packed)
         */
        ASTC_10x10,
        /**
         * VULKAN :
         *       VK_FORMAT_ASTC_12x10_UNORM_BLOCK : UNORM, SFLOAT, SRGB
         *       VK_FORMAT_ASTC_12x10_SRGB_BLOCK : SRGB
         *       VK_FORMAT_ASTC_12x10_SFLOAT_BLOCK : SFLOAT
         *       Compressed format (packed)
         */
        ASTC_12x10,
        /**
         * VULKAN :
         *       VK_FORMAT_ASTC_12x12_UNORM_BLOCK : UNORM, SFLOAT, SRGB
         *       VK_FORMAT_ASTC_12x12_SRGB_BLOCK : SRGB
         *       VK_FORMAT_ASTC_12x12_SFLOAT_BLOCK : SFLOAT
         *       Compressed format (packed)
         */
        ASTC_12x12,
        /**
         * VULKAN :
         *       VK_FORMAT_G8B8G8R8_422_UNORM : UNORM
         */
        G8B8G8R8_422,
        /**
         * VULKAN :
         *       VK_FORMAT_B8G8R8G8_422_UNORM : UNORM
         */
        B8G8R8G8_422,
        /**
         * VULKAN :
         *       VK_FORMAT_G8_B8_R8_3PLANE_420_UNORM : UNORM
         */
        G8_B8_R8_3PLANE_420,
        /**
         * VULKAN :
         *       VK_FORMAT_G8_B8R8_2PLANE_420_UNORM : UNORM
         */
        G8_B8R8_2PLANE_420,
        /**
         * VULKAN :
         *       VK_FORMAT_G8_B8_R8_3PLANE_422_UNORM : UNORM
         */
        G8_B8_R8_3PLANE_422,
        /**
         * VULKAN :
         *       VK_FORMAT_G8_B8R8_2PLANE_422_UNORM : UNORM
         */
        G8_B8R8_2PLANE_422,
        /**
         * VULKAN :
         *       VK_FORMAT_G8_B8_R8_3PLANE_444_UNORM : UNORM
         */
        G8_B8_R8_3PLANE_444,
        /**
         * VULKAN :
         *       VK_FORMAT_R10X6_UNORM_PACK16 : UNORM
         */
        R10X6,
        /**
         * VULKAN :
         *       VK_FORMAT_R10X6G10X6_UNORM_2PACK16 : UNORM
         */
        R10X6G10X6,
        /**
         * VULKAN :
         *       VK_FORMAT_R10X6G10X6B10X6A10X6_UNORM_4PACK16 : UNORM
         */
        R10X6G10X6B10X6A10X6,
        /**
         * VULKAN :
         *       VK_FORMAT_G10X6B10X6G10X6R10X6_422_UNORM_4PACK16 : UNORM
         */
        G10X6B10X6G10X6R10X6_422,
        /**
         * VULKAN :
         *       VK_FORMAT_B10X6G10X6R10X6G10X6_422_UNORM_4PACK16 : UNORM
         */
        B10X6G10X6R10X6G10X6_422,
        /**
         * VULKAN :
         *       VK_FORMAT_G10X6_B10X6_R10X6_3PLANE_420_UNORM_3PACK16 : UNORM
         */
        G10X6_B10X6_R10X6_3PLANE_420,
        /**
         * VULKAN :
         *       VK_FORMAT_G10X6_B10X6R10X6_2PLANE_420_UNORM_3PACK16 : UNORM
         */
        G10X6_B10X6R10X6_2PLANE_420,
        /**
         * VULKAN :
         *       VK_FORMAT_G10X6_B10X6_R10X6_3PLANE_422_UNORM_3PACK16 : UNORM
         */
        G10X6_B10X6_R10X6_3PLANE_422,
        /**
         * VULKAN :
         *       VK_FORMAT_G10X6_B10X6R10X6_2PLANE_422_UNORM_3PACK16 : UNORM
         */
        G10X6_B10X6R10X6_2PLANE_422,
        /**
         * VULKAN :
         *       VK_FORMAT_G10X6_B10X6_R10X6_3PLANE_444_UNORM_3PACK16 : UNORM
         */
        G10X6_B10X6_R10X6_3PLANE_444,
        /**
         * VULKAN :
         *       VK_FORMAT_R12X4_UNORM_PACK16 : UNORM
         */
        R12X4,
        /**
         * VULKAN :
         *       VK_FORMAT_R12X4G12X4_UNORM_2PACK16 : UNORM
         */
        R12X4G12X4,
        /**
         * VULKAN :
         *       VK_FORMAT_R12X4G12X4B12X4A12X4_UNORM_4PACK16 : UNORM
         */
        R12X4G12X4B12X4A12X4,
        /**
         * VULKAN :
         *       VK_FORMAT_G12X4B12X4G12X4R12X4_422_UNORM_4PACK16 : UNORM
         */
        G12X4B12X4G12X4R12X4_422,
        /**
         * VULKAN :
         *       VK_FORMAT_B12X4G12X4R12X4G12X4_422_UNORM_4PACK16 : UNORM
         */
        B12X4G12X4R12X4G12X4_422,
        /**
         * VULKAN :
         *       VK_FORMAT_G12X4_B12X4_R12X4_3PLANE_420_UNORM_3PACK16 : UNORM
         */
        G12X4_B12X4_R12X4_3PLANE_420,
        /**
         * VULKAN :
         *       VK_FORMAT_G12X4_B12X4R12X4_2PLANE_420_UNORM_3PACK16 : UNORM
         */
        G12X4_B12X4R12X4_2PLANE_420,
        /**
         * VULKAN :
         *       VK_FORMAT_G12X4_B12X4_R12X4_3PLANE_422_UNORM_3PACK16 : UNORM
         */
        G12X4_B12X4_R12X4_3PLANE_422,
        /**
         * VULKAN :
         *       VK_FORMAT_G12X4_B12X4R12X4_2PLANE_422_UNORM_3PACK16 : UNORM
         */
        G12X4_B12X4R12X4_2PLANE_422,
        /**
         * VULKAN :
         *       VK_FORMAT_G12X4_B12X4_R12X4_3PLANE_444_UNORM_3PACK16 : UNORM
         */
        G12X4_B12X4_R12X4_3PLANE_444,
        /**
         * VULKAN :
         *       VK_FORMAT_G16B16G16R16_422_UNORM : UNORM
         */
        G16B16G16R16_422,
        /**
         * VULKAN :
         *       VK_FORMAT_B16G16R16G16_422_UNORM : UNORM
         */
        B16G16R16G16_422,
        /**
         * VULKAN :
         *       VK_FORMAT_G16_B16_R16_3PLANE_420_UNORM : UNORM
         */
        G16_B16_R16_3PLANE_420,
        /**
         * VULKAN :
         *       VK_FORMAT_G16_B16R16_2PLANE_420_UNORM : UNORM
         */
        G16_B16R16_2PLANE_420,
        /**
         * VULKAN :
         *       VK_FORMAT_G16_B16_R16_3PLANE_422_UNORM : UNORM
         */
        G16_B16_R16_3PLANE_422,
        /**
         * VULKAN :
         *       VK_FORMAT_G16_B16R16_2PLANE_422_UNORM : UNORM
         */
        G16_B16R16_2PLANE_422,
        /**
         * VULKAN :
         *       VK_FORMAT_G16_B16_R16_3PLANE_444_UNORM : UNORM
         */
        G16_B16_R16_3PLANE_444,
        /**
         * VULKAN :
         *       VK_FORMAT_G8_B8R8_2PLANE_444_UNORM : UNORM
         */
        G8_B8R8_2PLANE_444,
        /**
         * VULKAN :
         *       VK_FORMAT_G10X6_B10X6R10X6_2PLANE_444_UNORM_3PACK16 : UNORM
         */
        G10X6_B10X6R10X6_2PLANE_444,
        /**
         * VULKAN :
         *       VK_FORMAT_G12X4_B12X4R12X4_2PLANE_444_UNORM_3PACK16 : UNORM
         */
        G12X4_B12X4R12X4_2PLANE_444,
        /**
         * VULKAN :
         *       VK_FORMAT_G16_B16R16_2PLANE_444_UNORM : UNORM
         */
        G16_B16R16_2PLANE_444,
        /**
         * VULKAN :
         *       VK_FORMAT_A4R4G4B4_UNORM_PACK16 : UNORM
         */
        A4R4G4B4,
        /**
         * VULKAN :
         *       VK_FORMAT_A4B4G4R4_UNORM_PACK16 : UNORM
         */
        A4B4G4R4,
        /**
         * VULKAN :
         *       VK_FORMAT_A1B5G5R5_UNORM_PACK16 : UNORM
         */
        A1B5G5R5,
        /**
         * VULKAN :
         *       VK_FORMAT_A8_UNORM : UNORM
         * DXGI :
         *       DXGI_FORMAT_A8_UNORM : UNORM
         */
        A8,
        /**
         * VULKAN :
         *       VK_FORMAT_PVRTC1_2BPP_UNORM_BLOCK_IMG : UNORM, SRGB
         *       VK_FORMAT_PVRTC1_2BPP_SRGB_BLOCK_IMG : SRGB
         *       Compressed format (packed)
         */
        PVRTC1_2BPP_IMG,
        /**
         * VULKAN :
         *       VK_FORMAT_PVRTC1_4BPP_UNORM_BLOCK_IMG : UNORM, SRGB
         *       VK_FORMAT_PVRTC1_4BPP_SRGB_BLOCK_IMG : SRGB
         *       Compressed format (packed)
         */
        PVRTC1_4BPP_IMG,
        /**
         * VULKAN :
         *       VK_FORMAT_PVRTC2_2BPP_UNORM_BLOCK_IMG : UNORM, SRGB
         *       VK_FORMAT_PVRTC2_2BPP_SRGB_BLOCK_IMG : SRGB
         *       Compressed format (packed)
         */
        PVRTC2_2BPP_IMG,
        /**
         * VULKAN :
         *       VK_FORMAT_PVRTC2_4BPP_UNORM_BLOCK_IMG : UNORM, SRGB
         *       VK_FORMAT_PVRTC2_4BPP_SRGB_BLOCK_IMG : SRGB
         *       Compressed format (packed)
         */
        PVRTC2_4BPP_IMG,
        /**
         * VULKAN :
         *       VK_FORMAT_R16G16_SFIXED5_NV : UNKNOWN
         */
        R16G16_SFIXED5_NV,
        /**
         * VULKAN :
         *       VK_FORMAT_R16G16_S10_5_NV : UNKNOWN
         */
        R16G16_S10_5_NV,
        /**
         * DXGI :
         *       DXGI_FORMAT_R32G8X24_TYPELESS : UNKNOWN
         */
        R32G8X24,
        /**
         * DXGI :
         *       DXGI_FORMAT_D32_FLOAT_S8X24_UINT : UINT
         */
        D32_FLOAT_S8X24,
        /**
         * DXGI :
         *       DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS : UNKNOWN
         */
        R32_FLOAT_X8X24,
        /**
         * DXGI :
         *       DXGI_FORMAT_X32_TYPELESS_G8X24_UINT : UINT
         */
        X32_TYPELESS_G8X24,
        /**
         * DXGI :
         *       DXGI_FORMAT_R10G10B10A2_TYPELESS : UNORM, UINT
         *       DXGI_FORMAT_R10G10B10A2_UNORM : UNORM
         *       DXGI_FORMAT_R10G10B10A2_UINT : UINT
         */
        R10G10B10A2,
        /**
         * DXGI :
         *       DXGI_FORMAT_R11G11B10_FLOAT : SFLOAT
         */
        R11G11B10,
        /**
         * DXGI :
         *       DXGI_FORMAT_R24G8_TYPELESS : UNKNOWN
         */
        R24G8,
        /**
         * DXGI :
         *       DXGI_FORMAT_D24_UNORM_S8_UINT : UINT
         */
        D24_UNORM_S8,
        /**
         * DXGI :
         *       DXGI_FORMAT_R24_UNORM_X8_TYPELESS : UNKNOWN
         */
        R24_UNORM_X8,
        /**
         * DXGI :
         *       DXGI_FORMAT_X24_TYPELESS_G8_UINT : UINT
         */
        X24_TYPELESS_G8,
        /**
         * DXGI :
         *       DXGI_FORMAT_R1_UNORM : UNORM
         */
        R1,
        /**
         * DXGI :
         *       DXGI_FORMAT_R9G9B9E5_SHAREDEXP : UNKNOWN
         */
        R9G9B9E5_SHAREDEXP,
        /**
         * DXGI :
         *       DXGI_FORMAT_R8G8_B8G8_UNORM : UNORM
         */
        R8G8_B8G8,
        /**
         * DXGI :
         *       DXGI_FORMAT_G8R8_G8B8_UNORM : UNORM
         */
        G8R8_G8B8,
        /**
         * DXGI :
         *       DXGI_FORMAT_B8G8R8X8_UNORM : UNORM, SRGB
         *       DXGI_FORMAT_B8G8R8X8_TYPELESS : UNKNOWN
         *       DXGI_FORMAT_B8G8R8X8_UNORM_SRGB : UNORM, SRGB
         */
        B8G8R8X8,
        /**
         * DXGI :
         *       DXGI_FORMAT_R10G10B10_XR_BIAS_A2_UNORM : UNORM
         */
        R10G10B10_XR_BIAS_A2,
        /**
         * DXGI :
         *       DXGI_FORMAT_BC6H_UF16 : UNKNOWN
         */
        BC6H_UF16,
        /**
         * DXGI :
         *       DXGI_FORMAT_BC6H_SF16 : UNKNOWN
         */
        BC6H_SF16,
        /**
         * DXGI :
         *       DXGI_FORMAT_AYUV : UNKNOWN
         */
        AYUV,
        /**
         * DXGI :
         *       DXGI_FORMAT_Y410 : UNKNOWN
         */
        Y410,
        /**
         * DXGI :
         *       DXGI_FORMAT_Y416 : UNKNOWN
         */
        Y416,
        /**
         * DXGI :
         *       DXGI_FORMAT_NV12 : UNKNOWN
         */
        NV12,
        /**
         * DXGI :
         *       DXGI_FORMAT_P010 : UNKNOWN
         */
        P010,
        /**
         * DXGI :
         *       DXGI_FORMAT_P016 : UNKNOWN
         */
        P016,
        /**
         * DXGI :
         *       DXGI_FORMAT_420_OPAQUE : UNKNOWN
         */
        FORMAT_420_OPAQUE,
        /**
         * DXGI :
         *       DXGI_FORMAT_YUY2 : UNKNOWN
         */
        YUY2,
        /**
         * DXGI :
         *       DXGI_FORMAT_Y210 : UNKNOWN
         */
        Y210,
        /**
         * DXGI :
         *       DXGI_FORMAT_Y216 : UNKNOWN
         */
        Y216,
        /**
         * DXGI :
         *       DXGI_FORMAT_NV11 : UNKNOWN
         */
        NV11,
        /**
         * DXGI :
         *       DXGI_FORMAT_AI44 : UNKNOWN
         */
        AI44,
        /**
         * DXGI :
         *       DXGI_FORMAT_IA44 : UNKNOWN
         */
        IA44,
        /**
         * DXGI :
         *       DXGI_FORMAT_P8 : UNKNOWN
         */
        P8,
        /**
         * DXGI :
         *       DXGI_FORMAT_A8P8 : UNKNOWN
         */
        A8P8,
        /**
         * DXGI :
         *       DXGI_FORMAT_P208 : UNKNOWN
         */
        P208,
        /**
         * DXGI :
         *       DXGI_FORMAT_V208 : UNKNOWN
         */
        V208,
        /**
         * DXGI :
         *       DXGI_FORMAT_V408 : UNKNOWN
         */
        V408,
        /**
         * DXGI :
         *       DXGI_FORMAT_SAMPLER_FEEDBACK_MIN_MIP_OPAQUE : UNKNOWN
         */
        SAMPLER_FEEDBACK_MIN_MIP_OPAQUE,
        /**
         * DXGI :
         *       DXGI_FORMAT_SAMPLER_FEEDBACK_MIP_REGION_USED_OPAQUE : UNKNOWN
         */
        SAMPLER_FEEDBACK_MIP_REGION_USED_OPAQUE,
        NUM/* = 152*/
    };

#define FOREACH_ResourceFormat(func) \
         func(ResourceFormatLayout::R4G4); \
         func(ResourceFormatLayout::R4G4B4A4); \
         func(ResourceFormatLayout::B4G4R4A4); \
         func(ResourceFormatLayout::R5G6B5); \
         func(ResourceFormatLayout::B5G6R5); \
         func(ResourceFormatLayout::R5G5B5A1); \
         func(ResourceFormatLayout::B5G5R5A1); \
         func(ResourceFormatLayout::A1R5G5B5); \
         func(ResourceFormatLayout::R8); \
         func(ResourceFormatLayout::R8G8); \
         func(ResourceFormatLayout::R8G8B8); \
         func(ResourceFormatLayout::B8G8R8); \
         func(ResourceFormatLayout::R8G8B8A8); \
         func(ResourceFormatLayout::B8G8R8A8); \
         func(ResourceFormatLayout::A8B8G8R8); \
         func(ResourceFormatLayout::A2R10G10B10); \
         func(ResourceFormatLayout::A2B10G10R10); \
         func(ResourceFormatLayout::R16); \
         func(ResourceFormatLayout::R16G16); \
         func(ResourceFormatLayout::R16G16B16); \
         func(ResourceFormatLayout::R16G16B16A16); \
         func(ResourceFormatLayout::R32); \
         func(ResourceFormatLayout::R32G32); \
         func(ResourceFormatLayout::R32G32B32); \
         func(ResourceFormatLayout::R32G32B32A32); \
         func(ResourceFormatLayout::R64); \
         func(ResourceFormatLayout::R64G64); \
         func(ResourceFormatLayout::R64G64B64); \
         func(ResourceFormatLayout::R64G64B64A64); \
         func(ResourceFormatLayout::B10G11R11); \
         func(ResourceFormatLayout::E5B9G9R9); \
         func(ResourceFormatLayout::D16); \
         func(ResourceFormatLayout::X8_D24); \
         func(ResourceFormatLayout::D32); \
         func(ResourceFormatLayout::S8); \
         func(ResourceFormatLayout::D16_S8); \
         func(ResourceFormatLayout::D24_S8); \
         func(ResourceFormatLayout::D32_S8); \
         func(ResourceFormatLayout::BC1_RGB); \
         func(ResourceFormatLayout::BC1_RGBA); \
         func(ResourceFormatLayout::BC2); \
         func(ResourceFormatLayout::BC3); \
         func(ResourceFormatLayout::BC4); \
         func(ResourceFormatLayout::BC5); \
         func(ResourceFormatLayout::BC6H); \
         func(ResourceFormatLayout::BC7); \
         func(ResourceFormatLayout::ETC2_R8G8B8); \
         func(ResourceFormatLayout::ETC2_R8G8B8A1); \
         func(ResourceFormatLayout::ETC2_R8G8B8A8); \
         func(ResourceFormatLayout::EAC_R11); \
         func(ResourceFormatLayout::EAC_R11G11); \
         func(ResourceFormatLayout::ASTC_4x4); \
         func(ResourceFormatLayout::ASTC_5x4); \
         func(ResourceFormatLayout::ASTC_5x5); \
         func(ResourceFormatLayout::ASTC_6x5); \
         func(ResourceFormatLayout::ASTC_6x6); \
         func(ResourceFormatLayout::ASTC_8x5); \
         func(ResourceFormatLayout::ASTC_8x6); \
         func(ResourceFormatLayout::ASTC_8x8); \
         func(ResourceFormatLayout::ASTC_10x5); \
         func(ResourceFormatLayout::ASTC_10x6); \
         func(ResourceFormatLayout::ASTC_10x8); \
         func(ResourceFormatLayout::ASTC_10x10); \
         func(ResourceFormatLayout::ASTC_12x10); \
         func(ResourceFormatLayout::ASTC_12x12); \
         func(ResourceFormatLayout::G8B8G8R8_422); \
         func(ResourceFormatLayout::B8G8R8G8_422); \
         func(ResourceFormatLayout::G8_B8_R8_3PLANE_420); \
         func(ResourceFormatLayout::G8_B8R8_2PLANE_420); \
         func(ResourceFormatLayout::G8_B8_R8_3PLANE_422); \
         func(ResourceFormatLayout::G8_B8R8_2PLANE_422); \
         func(ResourceFormatLayout::G8_B8_R8_3PLANE_444); \
         func(ResourceFormatLayout::R10X6); \
         func(ResourceFormatLayout::R10X6G10X6); \
         func(ResourceFormatLayout::R10X6G10X6B10X6A10X6); \
         func(ResourceFormatLayout::G10X6B10X6G10X6R10X6_422); \
         func(ResourceFormatLayout::B10X6G10X6R10X6G10X6_422); \
         func(ResourceFormatLayout::G10X6_B10X6_R10X6_3PLANE_420); \
         func(ResourceFormatLayout::G10X6_B10X6R10X6_2PLANE_420); \
         func(ResourceFormatLayout::G10X6_B10X6_R10X6_3PLANE_422); \
         func(ResourceFormatLayout::G10X6_B10X6R10X6_2PLANE_422); \
         func(ResourceFormatLayout::G10X6_B10X6_R10X6_3PLANE_444); \
         func(ResourceFormatLayout::R12X4); \
         func(ResourceFormatLayout::R12X4G12X4); \
         func(ResourceFormatLayout::R12X4G12X4B12X4A12X4); \
         func(ResourceFormatLayout::G12X4B12X4G12X4R12X4_422); \
         func(ResourceFormatLayout::B12X4G12X4R12X4G12X4_422); \
         func(ResourceFormatLayout::G12X4_B12X4_R12X4_3PLANE_420); \
         func(ResourceFormatLayout::G12X4_B12X4R12X4_2PLANE_420); \
         func(ResourceFormatLayout::G12X4_B12X4_R12X4_3PLANE_422); \
         func(ResourceFormatLayout::G12X4_B12X4R12X4_2PLANE_422); \
         func(ResourceFormatLayout::G12X4_B12X4_R12X4_3PLANE_444); \
         func(ResourceFormatLayout::G16B16G16R16_422); \
         func(ResourceFormatLayout::B16G16R16G16_422); \
         func(ResourceFormatLayout::G16_B16_R16_3PLANE_420); \
         func(ResourceFormatLayout::G16_B16R16_2PLANE_420); \
         func(ResourceFormatLayout::G16_B16_R16_3PLANE_422); \
         func(ResourceFormatLayout::G16_B16R16_2PLANE_422); \
         func(ResourceFormatLayout::G16_B16_R16_3PLANE_444); \
         func(ResourceFormatLayout::G8_B8R8_2PLANE_444); \
         func(ResourceFormatLayout::G10X6_B10X6R10X6_2PLANE_444); \
         func(ResourceFormatLayout::G12X4_B12X4R12X4_2PLANE_444); \
         func(ResourceFormatLayout::G16_B16R16_2PLANE_444); \
         func(ResourceFormatLayout::A4R4G4B4); \
         func(ResourceFormatLayout::A4B4G4R4); \
         func(ResourceFormatLayout::A1B5G5R5); \
         func(ResourceFormatLayout::A8); \
         func(ResourceFormatLayout::PVRTC1_2BPP_IMG); \
         func(ResourceFormatLayout::PVRTC1_4BPP_IMG); \
         func(ResourceFormatLayout::PVRTC2_2BPP_IMG); \
         func(ResourceFormatLayout::PVRTC2_4BPP_IMG); \
         func(ResourceFormatLayout::R16G16_SFIXED5_NV); \
         func(ResourceFormatLayout::R16G16_S10_5_NV); \
         func(ResourceFormatLayout::R32G8X24); \
         func(ResourceFormatLayout::D32_FLOAT_S8X24); \
         func(ResourceFormatLayout::R32_FLOAT_X8X24); \
         func(ResourceFormatLayout::X32_TYPELESS_G8X24); \
         func(ResourceFormatLayout::R10G10B10A2); \
         func(ResourceFormatLayout::R11G11B10); \
         func(ResourceFormatLayout::R24G8); \
         func(ResourceFormatLayout::D24_UNORM_S8); \
         func(ResourceFormatLayout::R24_UNORM_X8); \
         func(ResourceFormatLayout::X24_TYPELESS_G8); \
         func(ResourceFormatLayout::R1); \
         func(ResourceFormatLayout::R9G9B9E5_SHAREDEXP); \
         func(ResourceFormatLayout::R8G8_B8G8); \
         func(ResourceFormatLayout::G8R8_G8B8); \
         func(ResourceFormatLayout::B8G8R8X8); \
         func(ResourceFormatLayout::R10G10B10_XR_BIAS_A2); \
         func(ResourceFormatLayout::BC6H_UF16); \
         func(ResourceFormatLayout::BC6H_SF16); \
         func(ResourceFormatLayout::AYUV); \
         func(ResourceFormatLayout::Y410); \
         func(ResourceFormatLayout::Y416); \
         func(ResourceFormatLayout::NV12); \
         func(ResourceFormatLayout::P010); \
         func(ResourceFormatLayout::P016); \
         func(ResourceFormatLayout::FORMAT_420_OPAQUE); \
         func(ResourceFormatLayout::YUY2); \
         func(ResourceFormatLayout::Y210); \
         func(ResourceFormatLayout::Y216); \
         func(ResourceFormatLayout::NV11); \
         func(ResourceFormatLayout::AI44); \
         func(ResourceFormatLayout::IA44); \
         func(ResourceFormatLayout::P8); \
         func(ResourceFormatLayout::A8P8); \
         func(ResourceFormatLayout::P208); \
         func(ResourceFormatLayout::V208); \
         func(ResourceFormatLayout::V408); \
         func(ResourceFormatLayout::SAMPLER_FEEDBACK_MIN_MIP_OPAQUE); \
         func(ResourceFormatLayout::SAMPLER_FEEDBACK_MIP_REGION_USED_OPAQUE);

	/**
	 * @brief Flags that represent different value types supported by a specific format.
	 * INT = integer
	 * FLOAT = floating-point
	 * NORM = normalized integer (fixed-point [-1.0 ; 1.0])
	 * 
	 * S/U prefixes : Signed or Unsigned (mutually exclusive)
     * 
     * In this case there mustn't be any fixed underlying type, otherwise the only allowed values would be the enumerator types.
	 * 
	 * 
	 * See : https://learn.microsoft.com/en-us/windows/win32/direct3d10/d3d10-graphics-programming-guide-resources-data-conversion
	 */
	enum class ResourceFormatValueFlags : std::uint16_t
	{
        UNKNOWN = 0,
		UINT = 1,
		SINT = 1 << 1,
		UNORM = 1 << 2,
		SNORM = 1 << 3,
		FLOAT = 1 << 4,
		DEPTH = 1 << 5,
		STENCIL = 1 << 6,
		// Specific flag for typeless variants
		TYPELESS = 1 << 7,
        SRGB = 1 << 8,
        NUM_ValueTypeFlags = 10,

		/**
		 * @brief All integer values (signed and unsigned).
		 */
		INT_ALL = UINT | SINT,
		/**
		 * @brief All normalized integer values (signed and unsigned + sRGB).
		 */
		NORM_ALL = UNORM | SNORM | SRGB,
		/**
		 * @brief All numeric values (integers, normalized integers, float and sRGB).
		 */
		NUMERIC_ALL = INT_ALL | NORM_ALL | FLOAT | SRGB,
		/**
		 * @brief Depth+stencil.
		 */
		DEPTH_STENCIL = DEPTH | STENCIL,
	};

    /**
     * @brief
     *
     * D3D : D3D12_FORMAT_SUPPORT2 and D3D12_FORMAT_SUPPORT1 (no D3D12_FORMAT_SUPPORT)
     */
    enum class ResourceFormatUsageFlags : std::uint32_t
    {
        FORMAT_UNSUPPORTED = 0,
        // TEXTURE TYPES
        TEXTURE_1D = 1,
        TEXTURE_2D = 1 << 1,
        TEXTURE_3D = 1 << 2,
        TEXTURE_CUBE = 1 << 3,
        // TEXTURE FLAGS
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
        /**
         * @brief GatherCmp is not included, it might be if it is needed.
         */
        TEXTURE_OP_GATHER = 1 << 12,
        /*

        TODO : add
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
        /**
         * Whether a swap chain can be created with this format.
         */
        DISPLAYABLE = 1 << 18,
        /**
         * @brief Supports color blending operations.
         */
        FRAMEBUFFER_BLEND_COLOR = 1 << 19,
        BUFFER = 1 << 20,
        IA_VERTEX_BUFFER = 1 << 21,
        IA_INDEX_BUFFER = 1 << 22,
        STREAM_OUT_BUFFER = 1 << 23,

		TEXTURE_ALL = TEXTURE_1D | TEXTURE_2D | TEXTURE_3D | TEXTURE_CUBE,
        BUFFER_ALL = BUFFER | IA_INDEX_BUFFER | IA_VERTEX_BUFFER,

		MAX
	};

}

// Global namespace
ENUM_BITFLAG_OPERATORS(Earendil::Graphics::ResourceFormatUsageFlags)
ENUM_BITFLAG_OPERATORS(Earendil::Graphics::ResourceFormatValueFlags)

static_assert(Earendil::BitFlag<Earendil::Graphics::ResourceFormatValueFlags>);
static_assert(Earendil::BitFlag<Earendil::Graphics::ResourceFormatUsageFlags>);

namespace Earendil::Graphics
{
    namespace ResourceFormatHelpers
    {
        [[nodiscard]] constexpr bool IsSingleValueTypeValid(ResourceFormatValueFlags Value)
        {
            // First handle, specific individual values
            if (Value == ResourceFormatValueFlags::UNKNOWN || Value == ResourceFormatValueFlags::NUM_ValueTypeFlags)
            {
                return false;
            }

            static_assert(BitFlag<ResourceFormatValueFlags>);

            const int numeric_flags_num{ std::popcount(std::make_unsigned_t<std::underlying_type_t<ResourceFormatValueFlags>>(std::to_underlying((Value & ResourceFormatValueFlags::NUMERIC_ALL)))) };
            const bool depth_stencil_any{ (Value & ResourceFormatValueFlags::DEPTH_STENCIL) != ResourceFormatValueFlags::UNKNOWN };
            const bool srgb_set{ (Value & ResourceFormatValueFlags::SRGB) != ResourceFormatValueFlags::UNKNOWN };

            // If at least one numeric type value and depth/stencil, invalid
            if (numeric_flags_num > 0 && depth_stencil_any)
            {
                return false;
            }

            // If depth/stencil and sRGB, invalid
            if (depth_stencil_any && srgb_set)
            {
                return false;
            }

            // If more than one numeric type flag set
            if (numeric_flags_num > 1)
            {
                return false;
            }

            return true;
        }
    }

    struct ResourceFormat
    {
    public:
        ResourceFormatLayout FormatLayout;
        ResourceFormatValueFlags ValueType;

    public:
        auto operator<=>(const ResourceFormat&) const = default;

        [[nodiscard]] constexpr bool IsValid() const
        {
            return FormatLayout != ResourceFormatLayout::NUM && ResourceFormatHelpers::IsSingleValueTypeValid(ValueType);
        }
    };

    constexpr ResourceFormat INVALID_RESOURCE_FORMAT{ .FormatLayout = ResourceFormatLayout::NUM, .ValueType = ResourceFormatValueFlags::UNKNOWN };


	struct EARENDIL_API ResourceFormatInfo
	{
	public:
		/**
		 * @brief This struct stores platform and API-specific data for a single resource format :
         * - Size of one block in bytes
         * - Size of one block in pixels
         * - Supported usages
         * - Supported value types
         * 
         * D3D : https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/hardware-support-for-direct3d-12-1-formats
		 */
		struct SupportInfo
		{
		public:
            EARENDIL_API explicit SupportInfo(std::uint8_t BytesPerBlock, std::uint8_t BlockSizeX, std::uint8_t BlockSizeY, std::uint8_t BlockSizeZ, const std::map<ResourceFormatValueFlags, std::pair<ResourceFormatUsageFlags, std::uint32_t>>& ValueSupport);

        public:

			// API-specific fields
            /**
             * @brief Size of one block of data in bytes.
             */
			std::uint8_t BytesPerBlock;
			/**
			 * @brief Number of pixels per block, in X direction. For uncompressed formats, it should be 1.
			 */
			std::uint8_t BlockSizeX;
            /**
             * @brief Number of pixels per block, in Y direction. For uncompressed formats, it should be 1.
             */
			std::uint8_t BlockSizeY;
            /**
             * @brief Number of pixels per block, in Z direction. For uncompressed formats, it should be 1.
             */
			std::uint8_t BlockSizeZ;
            /**
			 * The type of values stored by this format (floats/integers/normalized/depth+stencil/typeless a.k.a. any).
			 * The default value (ResourceFormatValueFlags::UNKNOWN) indicates an unset compatibility.
			 */
            ResourceFormatValueFlags TypeCompatibility{ ResourceFormatValueFlags::UNKNOWN };


            // TODO : in C++23, switch to flat_map as it provides better performance for queries
            /**
             * Associates value types (INT, FLOAT, UNORM), with the corresponding pair of resource usage flags and per-API enum value.
             * std::uint32_t : This is the value of the API-specific enum, to be cast to the appropriate type (DXGI_FORMAT, VkFormat)
             */
            std::map<ResourceFormatValueFlags, std::pair<ResourceFormatUsageFlags, std::uint32_t>> PlatformAPIFormatPerValueType;
		};
	public:

		constexpr ResourceFormatInfo() = default;
		/**
		 * @param CorrespondingEnum The enum key that uniquely identifies this format.
		 * @param Name Human readable name of the format, used only in debug builds.
		 * @param NumComponents Number of components (channels). Ex: RGBA = 4 components. 0 is invalid (checked at compile time).
		 * @param TypeCompatibility Compatibility bitflag of the format (flags : ValueTypeFlags enum).
		 */
		constexpr ResourceFormatInfo(ResourceFormatLayout CorrespondingEnum, std::string_view Name, std::uint8_t NumComponents, [[maybe_unused]] ResourceFormatValueFlags TypeCompatibility)
			: FormatEnum{ CorrespondingEnum }
			, Name{ Name }
			, NumComponents{ NumComponents }
			, RuntimeAPIInfo{ std::nullopt }
#if defined(EARENDIL_DEBUG)
			, DebugTypeCompatibility{ TypeCompatibility }
#endif
		{
			ASSERT(NumComponents > 0);
		}

		/**
		 * @brief This function allows to test if the resource format is supported on this platform, with this Graphics Abstraction Layer.
		 * @return true if SupportedUsages isn't ResourceFormatUsageFlags::FORMAT_UNSUPPORTED, false otherwise.
		 */
		[[nodiscard]] bool IsSupported() const;

        // Getters

        [[nodiscard]] constexpr ResourceFormatLayout GetResourceFormat() const { return FormatEnum; };
        [[nodiscard]] constexpr const std::string_view GetName() const { return Name; };
		/**
		 * @brief Getter for the number of components of the format. RGBA = 4 components.
		 * This is not in SupportInfo as it shouldn't change per platform or per-API.
		 * @return The number of components/channels.
		 */
        [[nodiscard]] constexpr std::uint8_t GetNumComponents() const { return NumComponents; };

		// Per API support methods

        [[nodiscard]] std::optional<const SupportInfo> GetSupportInfo() const;
		void SetSupportInfo(const SupportInfo& SupportInfo);
		/**
		 * @brief Use this to set the format as unsupported or unknown support.
		 */
		void ResetSupportInfo();

        [[nodiscard]] bool SupportsValueType(ResourceFormatValueFlags ValueType) const;
        [[nodiscard]] bool SupportsUsage(ResourceFormatValueFlags ValueType, ResourceFormatUsageFlags Usage) const;
        [[nodiscard]] std::optional<std::uint32_t> GetAPIEnumValue(ResourceFormatValueFlags ValueType) const;

	private:
		// Common fields, that do not change based on the actual IGraphicsService implementation/underlying API. Initialized in IGraphicsDevice constructor.
		
		/**
		 * @brief The format enum key, associated with this format info. Allows for reverse lookup.
		 */
		ResourceFormatLayout FormatEnum{ ResourceFormatLayout::NUM };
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

		// Runtime per-API fields, can be set using SetSupportInfo and reset with ResetSupportInfo to indicate lack of support in a specific IGraphicsService implementation.
		std::optional<SupportInfo> RuntimeAPIInfo;
#if defined(EARENDIL_DEBUG)
        /**
         * The type of values that can be stored by this format (floats/integers/normalized/depth+stencil/typeless a.k.a. any).
         * The default value (ValueTypeFlags::UNKNOWN) indicates an unset compatibility.
         * This is only added in debug builds, because the generated data in IGraphicsService's constructor knows
         * about the supported value types before they are actually tested by the API.
         */
        ResourceFormatValueFlags DebugTypeCompatibility{ ResourceFormatValueFlags::UNKNOWN };
#endif

        static inline const char* const RESOURCE_FORMAT_LOGGER{ "LogResourceFormat" };
	};
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCE_FORMAT_H