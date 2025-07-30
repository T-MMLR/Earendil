#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCE_FORMAT_H
#define EARENDIL_CORE_GRAPHICS_RESOURCE_FORMAT_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <string_view> // std::string_view
#include <cstddef> // std::int8_t
#include <optional> // std::optional

namespace Earendil::Graphics
{
	enum class Generated_ResourceFormat
	{
        /**
         * VULKAN : VK_FORMAT_R4G4_UNORM_PACK8
         */
        R4G4,
        /**
         * VULKAN : VK_FORMAT_R4G4B4A4_UNORM_PACK16
         */
        R4G4B4A4,
        /**
         * VULKAN : VK_FORMAT_B4G4R4A4_UNORM_PACK16
         * DXGI : DXGI_FORMAT_B4G4R4A4_UNORM
         */
        B4G4R4A4,
        /**
         * VULKAN : VK_FORMAT_R5G6B5_UNORM_PACK16
         */
        R5G6B5,
        /**
         * VULKAN : VK_FORMAT_B5G6R5_UNORM_PACK16
         * DXGI : DXGI_FORMAT_B5G6R5_UNORM
         */
        B5G6R5,
        /**
         * VULKAN : VK_FORMAT_R5G5B5A1_UNORM_PACK16
         */
        R5G5B5A1,
        /**
         * VULKAN : VK_FORMAT_B5G5R5A1_UNORM_PACK16
         * DXGI : DXGI_FORMAT_B5G5R5A1_UNORM
         */
        B5G5R5A1,
        /**
         * VULKAN : VK_FORMAT_A1R5G5B5_UNORM_PACK16
         */
        A1R5G5B5,
        /**
         * VULKAN : VK_FORMAT_R8_UNORM
         * DXGI : DXGI_FORMAT_R8_TYPELESS
         */
        R8,
        /**
         * VULKAN : VK_FORMAT_R8G8_UNORM
         * DXGI : DXGI_FORMAT_R8G8_TYPELESS
         */
        R8G8,
        /**
         * VULKAN : VK_FORMAT_R8G8_USCALED
         */
        R8G8_USCALED,
        /**
         * VULKAN : VK_FORMAT_R8G8_SSCALED
         */
        R8G8_SSCALED,
        /**
         * VULKAN : VK_FORMAT_R8G8B8_UNORM
         */
        R8G8B8,
        /**
         * VULKAN : VK_FORMAT_R8G8B8_USCALED
         */
        R8G8B8_USCALED,
        /**
         * VULKAN : VK_FORMAT_R8G8B8_SSCALED
         */
        R8G8B8_SSCALED,
        /**
         * VULKAN : VK_FORMAT_B8G8R8_UNORM
         */
        B8G8R8,
        /**
         * VULKAN : VK_FORMAT_B8G8R8_USCALED
         */
        B8G8R8_USCALED,
        /**
         * VULKAN : VK_FORMAT_B8G8R8_SSCALED
         */
        B8G8R8_SSCALED,
        /**
         * VULKAN : VK_FORMAT_R8G8B8A8_UNORM
         * DXGI : DXGI_FORMAT_R8G8B8A8_TYPELESS
         */
        R8G8B8A8,
        /**
         * VULKAN : VK_FORMAT_R8G8B8A8_USCALED
         */
        R8G8B8A8_USCALED,
        /**
         * VULKAN : VK_FORMAT_R8G8B8A8_SSCALED
         */
        R8G8B8A8_SSCALED,
        /**
         * VULKAN : VK_FORMAT_B8G8R8A8_UNORM
         * DXGI : DXGI_FORMAT_B8G8R8A8_UNORM
         */
        B8G8R8A8,
        /**
         * VULKAN : VK_FORMAT_B8G8R8A8_USCALED
         */
        B8G8R8A8_USCALED,
        /**
         * VULKAN : VK_FORMAT_B8G8R8A8_SSCALED
         */
        B8G8R8A8_SSCALED,
        /**
         * VULKAN : VK_FORMAT_A8B8G8R8_UNORM_PACK32
         */
        A8B8G8R8,
        /**
         * VULKAN : VK_FORMAT_A8B8G8R8_USCALED_PACK32
         */
        A8B8G8R8_USCALED,
        /**
         * VULKAN : VK_FORMAT_A8B8G8R8_SSCALED_PACK32
         */
        A8B8G8R8_SSCALED,
        /**
         * VULKAN : VK_FORMAT_A2R10G10B10_UNORM_PACK32
         */
        A2R10G10B10,
        /**
         * VULKAN : VK_FORMAT_A2R10G10B10_USCALED_PACK32
         */
        A2R10G10B10_USCALED,
        /**
         * VULKAN : VK_FORMAT_A2R10G10B10_SSCALED_PACK32
         */
        A2R10G10B10_SSCALED,
        /**
         * VULKAN : VK_FORMAT_A2B10G10R10_UNORM_PACK32
         */
        A2B10G10R10,
        /**
         * VULKAN : VK_FORMAT_A2B10G10R10_USCALED_PACK32
         */
        A2B10G10R10_USCALED,
        /**
         * VULKAN : VK_FORMAT_A2B10G10R10_SSCALED_PACK32
         */
        A2B10G10R10_SSCALED,
        /**
         * VULKAN : VK_FORMAT_R16_UNORM
         * DXGI : DXGI_FORMAT_R16_TYPELESS
         */
        R16,
        /**
         * VULKAN : VK_FORMAT_R16_USCALED
         */
        R16_USCALED,
        /**
         * VULKAN : VK_FORMAT_R16_SSCALED
         */
        R16_SSCALED,
        /**
         * VULKAN : VK_FORMAT_R16G16_UNORM
         * DXGI : DXGI_FORMAT_R16G16_TYPELESS
         */
        R16G16,
        /**
         * VULKAN : VK_FORMAT_R16G16_USCALED
         */
        R16G16_USCALED,
        /**
         * VULKAN : VK_FORMAT_R16G16_SSCALED
         */
        R16G16_SSCALED,
        /**
         * VULKAN : VK_FORMAT_R16G16B16_UNORM
         */
        R16G16B16,
        /**
         * VULKAN : VK_FORMAT_R16G16B16_USCALED
         */
        R16G16B16_USCALED,
        /**
         * VULKAN : VK_FORMAT_R16G16B16_SSCALED
         */
        R16G16B16_SSCALED,
        /**
         * VULKAN : VK_FORMAT_R16G16B16A16_UNORM
         * DXGI : DXGI_FORMAT_R16G16B16A16_TYPELESS
         */
        R16G16B16A16,
        /**
         * VULKAN : VK_FORMAT_R16G16B16A16_USCALED
         */
        R16G16B16A16_USCALED,
        /**
         * VULKAN : VK_FORMAT_R16G16B16A16_SSCALED
         */
        R16G16B16A16_SSCALED,
        /**
         * VULKAN : VK_FORMAT_R32_UINT
         * DXGI : DXGI_FORMAT_R32_TYPELESS
         */
        R32,
        /**
         * VULKAN : VK_FORMAT_R32G32_UINT
         * DXGI : DXGI_FORMAT_R32G32_TYPELESS
         */
        R32G32,
        /**
         * VULKAN : VK_FORMAT_R32G32B32_UINT
         * DXGI : DXGI_FORMAT_R32G32B32_TYPELESS
         */
        R32G32B32,
        /**
         * VULKAN : VK_FORMAT_R32G32B32A32_UINT
         * DXGI : DXGI_FORMAT_R32G32B32A32_TYPELESS
         */
        R32G32B32A32,
        /**
         * VULKAN : VK_FORMAT_R64_UINT
         */
        R64,
        /**
         * VULKAN : VK_FORMAT_R64G64_UINT
         */
        R64G64,
        /**
         * VULKAN : VK_FORMAT_R64G64B64_UINT
         */
        R64G64B64,
        /**
         * VULKAN : VK_FORMAT_R64G64B64A64_UINT
         */
        R64G64B64A64,
        /**
         * VULKAN : VK_FORMAT_B10G11R11_UFLOAT_PACK32
         */
        B10G11R11,
        /**
         * VULKAN : VK_FORMAT_E5B9G9R9_UFLOAT_PACK32
         */
        E5B9G9R9,
        /**
         * VULKAN : VK_FORMAT_D16_UNORM
         * DXGI : DXGI_FORMAT_D16_UNORM
         */
        D16,
        /**
         * VULKAN : VK_FORMAT_X8_D24_UNORM_PACK32
         */
        X8_D24,
        /**
         * VULKAN : VK_FORMAT_D32_SFLOAT
         * DXGI : DXGI_FORMAT_D32_FLOAT
         */
        D32,
        /**
         * VULKAN : VK_FORMAT_S8_UINT
         */
        S8,
        /**
         * VULKAN : VK_FORMAT_D16_UNORM_S8_UINT
         */
        D16_S8,
        /**
         * VULKAN : VK_FORMAT_D24_UNORM_S8_UINT
         */
        D24_S8,
        /**
         * VULKAN : VK_FORMAT_D32_SFLOAT_S8_UINT
         */
        D32_S8,
        /**
         * VULKAN : VK_FORMAT_BC1_RGB_UNORM_BLOCK
         */
        BC1_RGB,
        /**
         * VULKAN : VK_FORMAT_BC1_RGBA_UNORM_BLOCK
         */
        BC1_RGBA,
        /**
         * VULKAN : VK_FORMAT_BC2_UNORM_BLOCK
         * DXGI : DXGI_FORMAT_BC2_TYPELESS
         */
        BC2,
        /**
         * VULKAN : VK_FORMAT_BC3_UNORM_BLOCK
         * DXGI : DXGI_FORMAT_BC3_TYPELESS
         */
        BC3,
        /**
         * VULKAN : VK_FORMAT_BC4_UNORM_BLOCK
         * DXGI : DXGI_FORMAT_BC4_TYPELESS
         */
        BC4,
        /**
         * VULKAN : VK_FORMAT_BC5_UNORM_BLOCK
         * DXGI : DXGI_FORMAT_BC5_TYPELESS
         */
        BC5,
        /**
         * VULKAN : VK_FORMAT_BC6H_UFLOAT_BLOCK
         * DXGI : DXGI_FORMAT_BC6H_TYPELESS
         */
        BC6H,
        /**
         * VULKAN : VK_FORMAT_BC7_UNORM_BLOCK
         * DXGI : DXGI_FORMAT_BC7_TYPELESS
         */
        BC7,
        /**
         * VULKAN : VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK
         */
        ETC2_R8G8B8,
        /**
         * VULKAN : VK_FORMAT_ETC2_R8G8B8A1_UNORM_BLOCK
         */
        ETC2_R8G8B8A1,
        /**
         * VULKAN : VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK
         */
        ETC2_R8G8B8A8,
        /**
         * VULKAN : VK_FORMAT_EAC_R11_UNORM_BLOCK
         */
        EAC_R11,
        /**
         * VULKAN : VK_FORMAT_EAC_R11G11_UNORM_BLOCK
         */
        EAC_R11G11,
        /**
         * VULKAN : VK_FORMAT_ASTC_4x4_UNORM_BLOCK
         */
        ASTC_4x4,
        /**
         * VULKAN : VK_FORMAT_ASTC_5x4_UNORM_BLOCK
         */
        ASTC_5x4,
        /**
         * VULKAN : VK_FORMAT_ASTC_5x5_UNORM_BLOCK
         */
        ASTC_5x5,
        /**
         * VULKAN : VK_FORMAT_ASTC_6x5_UNORM_BLOCK
         */
        ASTC_6x5,
        /**
         * VULKAN : VK_FORMAT_ASTC_6x6_UNORM_BLOCK
         */
        ASTC_6x6,
        /**
         * VULKAN : VK_FORMAT_ASTC_8x5_UNORM_BLOCK
         */
        ASTC_8x5,
        /**
         * VULKAN : VK_FORMAT_ASTC_8x6_UNORM_BLOCK
         */
        ASTC_8x6,
        /**
         * VULKAN : VK_FORMAT_ASTC_8x8_UNORM_BLOCK
         */
        ASTC_8x8,
        /**
         * VULKAN : VK_FORMAT_ASTC_10x5_UNORM_BLOCK
         */
        ASTC_10x5,
        /**
         * VULKAN : VK_FORMAT_ASTC_10x6_UNORM_BLOCK
         */
        ASTC_10x6,
        /**
         * VULKAN : VK_FORMAT_ASTC_10x8_UNORM_BLOCK
         */
        ASTC_10x8,
        /**
         * VULKAN : VK_FORMAT_ASTC_10x10_UNORM_BLOCK
         */
        ASTC_10x10,
        /**
         * VULKAN : VK_FORMAT_ASTC_12x10_UNORM_BLOCK
         */
        ASTC_12x10,
        /**
         * VULKAN : VK_FORMAT_ASTC_12x12_UNORM_BLOCK
         */
        ASTC_12x12,
        /**
         * VULKAN : VK_FORMAT_G8B8G8R8_422_UNORM
         */
        G8B8G8R8_422,
        /**
         * VULKAN : VK_FORMAT_B8G8R8G8_422_UNORM
         */
        B8G8R8G8_422,
        /**
         * VULKAN : VK_FORMAT_G8_B8_R8_3PLANE_420_UNORM
         */
        G8_B8_R8_3PLANE_420,
        /**
         * VULKAN : VK_FORMAT_G8_B8R8_2PLANE_420_UNORM
         */
        G8_B8R8_2PLANE_420,
        /**
         * VULKAN : VK_FORMAT_G8_B8_R8_3PLANE_422_UNORM
         */
        G8_B8_R8_3PLANE_422,
        /**
         * VULKAN : VK_FORMAT_G8_B8R8_2PLANE_422_UNORM
         */
        G8_B8R8_2PLANE_422,
        /**
         * VULKAN : VK_FORMAT_G8_B8_R8_3PLANE_444_UNORM
         */
        G8_B8_R8_3PLANE_444,
        /**
         * VULKAN : VK_FORMAT_R10X6_UNORM_PACK16
         */
        R10X6,
        /**
         * VULKAN : VK_FORMAT_R10X6G10X6_UNORM_2PACK16
         */
        R10X6G10X6,
        /**
         * VULKAN : VK_FORMAT_R10X6G10X6B10X6A10X6_UNORM_4PACK16
         */
        R10X6G10X6B10X6A10X6,
        /**
         * VULKAN : VK_FORMAT_G10X6B10X6G10X6R10X6_422_UNORM_4PACK16
         */
        G10X6B10X6G10X6R10X6_422,
        /**
         * VULKAN : VK_FORMAT_B10X6G10X6R10X6G10X6_422_UNORM_4PACK16
         */
        B10X6G10X6R10X6G10X6_422,
        /**
         * VULKAN : VK_FORMAT_G10X6_B10X6_R10X6_3PLANE_420_UNORM_3PACK16
         */
        G10X6_B10X6_R10X6_3PLANE_420,
        /**
         * VULKAN : VK_FORMAT_G10X6_B10X6R10X6_2PLANE_420_UNORM_3PACK16
         */
        G10X6_B10X6R10X6_2PLANE_420,
        /**
         * VULKAN : VK_FORMAT_G10X6_B10X6_R10X6_3PLANE_422_UNORM_3PACK16
         */
        G10X6_B10X6_R10X6_3PLANE_422,
        /**
         * VULKAN : VK_FORMAT_G10X6_B10X6R10X6_2PLANE_422_UNORM_3PACK16
         */
        G10X6_B10X6R10X6_2PLANE_422,
        /**
         * VULKAN : VK_FORMAT_G10X6_B10X6_R10X6_3PLANE_444_UNORM_3PACK16
         */
        G10X6_B10X6_R10X6_3PLANE_444,
        /**
         * VULKAN : VK_FORMAT_R12X4_UNORM_PACK16
         */
        R12X4,
        /**
         * VULKAN : VK_FORMAT_R12X4G12X4_UNORM_2PACK16
         */
        R12X4G12X4,
        /**
         * VULKAN : VK_FORMAT_R12X4G12X4B12X4A12X4_UNORM_4PACK16
         */
        R12X4G12X4B12X4A12X4,
        /**
         * VULKAN : VK_FORMAT_G12X4B12X4G12X4R12X4_422_UNORM_4PACK16
         */
        G12X4B12X4G12X4R12X4_422,
        /**
         * VULKAN : VK_FORMAT_B12X4G12X4R12X4G12X4_422_UNORM_4PACK16
         */
        B12X4G12X4R12X4G12X4_422,
        /**
         * VULKAN : VK_FORMAT_G12X4_B12X4_R12X4_3PLANE_420_UNORM_3PACK16
         */
        G12X4_B12X4_R12X4_3PLANE_420,
        /**
         * VULKAN : VK_FORMAT_G12X4_B12X4R12X4_2PLANE_420_UNORM_3PACK16
         */
        G12X4_B12X4R12X4_2PLANE_420,
        /**
         * VULKAN : VK_FORMAT_G12X4_B12X4_R12X4_3PLANE_422_UNORM_3PACK16
         */
        G12X4_B12X4_R12X4_3PLANE_422,
        /**
         * VULKAN : VK_FORMAT_G12X4_B12X4R12X4_2PLANE_422_UNORM_3PACK16
         */
        G12X4_B12X4R12X4_2PLANE_422,
        /**
         * VULKAN : VK_FORMAT_G12X4_B12X4_R12X4_3PLANE_444_UNORM_3PACK16
         */
        G12X4_B12X4_R12X4_3PLANE_444,
        /**
         * VULKAN : VK_FORMAT_G16B16G16R16_422_UNORM
         */
        G16B16G16R16_422,
        /**
         * VULKAN : VK_FORMAT_B16G16R16G16_422_UNORM
         */
        B16G16R16G16_422,
        /**
         * VULKAN : VK_FORMAT_G16_B16_R16_3PLANE_420_UNORM
         */
        G16_B16_R16_3PLANE_420,
        /**
         * VULKAN : VK_FORMAT_G16_B16R16_2PLANE_420_UNORM
         */
        G16_B16R16_2PLANE_420,
        /**
         * VULKAN : VK_FORMAT_G16_B16_R16_3PLANE_422_UNORM
         */
        G16_B16_R16_3PLANE_422,
        /**
         * VULKAN : VK_FORMAT_G16_B16R16_2PLANE_422_UNORM
         */
        G16_B16R16_2PLANE_422,
        /**
         * VULKAN : VK_FORMAT_G16_B16_R16_3PLANE_444_UNORM
         */
        G16_B16_R16_3PLANE_444,
        /**
         * VULKAN : VK_FORMAT_G8_B8R8_2PLANE_444_UNORM
         */
        G8_B8R8_2PLANE_444,
        /**
         * VULKAN : VK_FORMAT_G10X6_B10X6R10X6_2PLANE_444_UNORM_3PACK16
         */
        G10X6_B10X6R10X6_2PLANE_444,
        /**
         * VULKAN : VK_FORMAT_G12X4_B12X4R12X4_2PLANE_444_UNORM_3PACK16
         */
        G12X4_B12X4R12X4_2PLANE_444,
        /**
         * VULKAN : VK_FORMAT_G16_B16R16_2PLANE_444_UNORM
         */
        G16_B16R16_2PLANE_444,
        /**
         * VULKAN : VK_FORMAT_A4R4G4B4_UNORM_PACK16
         */
        A4R4G4B4,
        /**
         * VULKAN : VK_FORMAT_A4B4G4R4_UNORM_PACK16
         */
        A4B4G4R4,
        /**
         * VULKAN : VK_FORMAT_A1B5G5R5_UNORM_PACK16
         */
        A1B5G5R5,
        /**
         * VULKAN : VK_FORMAT_A8_UNORM
         * DXGI : DXGI_FORMAT_A8_UNORM
         */
        A8,
        /**
         * VULKAN : VK_FORMAT_PVRTC1_2BPP_UNORM_BLOCK_IMG
         */
        PVRTC1_2BPP_IMG,
        /**
         * VULKAN : VK_FORMAT_PVRTC1_4BPP_UNORM_BLOCK_IMG
         */
        PVRTC1_4BPP_IMG,
        /**
         * VULKAN : VK_FORMAT_PVRTC2_2BPP_UNORM_BLOCK_IMG
         */
        PVRTC2_2BPP_IMG,
        /**
         * VULKAN : VK_FORMAT_PVRTC2_4BPP_UNORM_BLOCK_IMG
         */
        PVRTC2_4BPP_IMG,
        /**
         * VULKAN : VK_FORMAT_R8_BOOL_ARM
         */
        R8_BOOL_ARM,
        /**
         * VULKAN : VK_FORMAT_R16G16_SFIXED5_NV
         */
        R16G16_SFIXED5_NV,
        /**
         * VULKAN : VK_FORMAT_R10X6_UINT_PACK16_ARM
         */
        R10X6_ARM,
        /**
         * VULKAN : VK_FORMAT_R10X6G10X6_UINT_2PACK16_ARM
         */
        R10X6G10X6_ARM,
        /**
         * VULKAN : VK_FORMAT_R10X6G10X6B10X6A10X6_UINT_4PACK16_ARM
         */
        R10X6G10X6B10X6A10X6_ARM,
        /**
         * VULKAN : VK_FORMAT_R12X4_UINT_PACK16_ARM
         */
        R12X4_ARM,
        /**
         * VULKAN : VK_FORMAT_R12X4G12X4_UINT_2PACK16_ARM
         */
        R12X4G12X4_ARM,
        /**
         * VULKAN : VK_FORMAT_R12X4G12X4B12X4A12X4_UINT_4PACK16_ARM
         */
        R12X4G12X4B12X4A12X4_ARM,
        /**
         * VULKAN : VK_FORMAT_R14X2_UINT_PACK16_ARM
         */
        R14X2_ARM,
        /**
         * VULKAN : VK_FORMAT_R14X2G14X2_UINT_2PACK16_ARM
         */
        R14X2G14X2_ARM,
        /**
         * VULKAN : VK_FORMAT_R14X2G14X2B14X2A14X2_UINT_4PACK16_ARM
         */
        R14X2G14X2B14X2A14X2_ARM,
        /**
         * VULKAN : VK_FORMAT_G14X2_B14X2R14X2_2PLANE_420_UNORM_3PACK16_ARM
         */
        G14X2_B14X2R14X2_2PLANE_420_ARM,
        /**
         * VULKAN : VK_FORMAT_G14X2_B14X2R14X2_2PLANE_422_UNORM_3PACK16_ARM
         */
        G14X2_B14X2R14X2_2PLANE_422_ARM,
        /**
         * VULKAN : VK_FORMAT_ASTC_4x4_SFLOAT_BLOCK_EXT
         */
        ASTC_4x4_EXT,
        /**
         * VULKAN : VK_FORMAT_ASTC_5x4_SFLOAT_BLOCK_EXT
         */
        ASTC_5x4_EXT,
        /**
         * VULKAN : VK_FORMAT_ASTC_5x5_SFLOAT_BLOCK_EXT
         */
        ASTC_5x5_EXT,
        /**
         * VULKAN : VK_FORMAT_ASTC_6x5_SFLOAT_BLOCK_EXT
         */
        ASTC_6x5_EXT,
        /**
         * VULKAN : VK_FORMAT_ASTC_6x6_SFLOAT_BLOCK_EXT
         */
        ASTC_6x6_EXT,
        /**
         * VULKAN : VK_FORMAT_ASTC_8x5_SFLOAT_BLOCK_EXT
         */
        ASTC_8x5_EXT,
        /**
         * VULKAN : VK_FORMAT_ASTC_8x6_SFLOAT_BLOCK_EXT
         */
        ASTC_8x6_EXT,
        /**
         * VULKAN : VK_FORMAT_ASTC_8x8_SFLOAT_BLOCK_EXT
         */
        ASTC_8x8_EXT,
        /**
         * VULKAN : VK_FORMAT_ASTC_10x5_SFLOAT_BLOCK_EXT
         */
        ASTC_10x5_EXT,
        /**
         * VULKAN : VK_FORMAT_ASTC_10x6_SFLOAT_BLOCK_EXT
         */
        ASTC_10x6_EXT,
        /**
         * VULKAN : VK_FORMAT_ASTC_10x8_SFLOAT_BLOCK_EXT
         */
        ASTC_10x8_EXT,
        /**
         * VULKAN : VK_FORMAT_ASTC_10x10_SFLOAT_BLOCK_EXT
         */
        ASTC_10x10_EXT,
        /**
         * VULKAN : VK_FORMAT_ASTC_12x10_SFLOAT_BLOCK_EXT
         */
        ASTC_12x10_EXT,
        /**
         * VULKAN : VK_FORMAT_ASTC_12x12_SFLOAT_BLOCK_EXT
         */
        ASTC_12x12_EXT,
        /**
         * VULKAN : VK_FORMAT_G8B8G8R8_422_UNORM_KHR
         */
        G8B8G8R8_422_KHR,
        /**
         * VULKAN : VK_FORMAT_B8G8R8G8_422_UNORM_KHR
         */
        B8G8R8G8_422_KHR,
        /**
         * VULKAN : VK_FORMAT_G8_B8_R8_3PLANE_420_UNORM_KHR
         */
        G8_B8_R8_3PLANE_420_KHR,
        /**
         * VULKAN : VK_FORMAT_G8_B8R8_2PLANE_420_UNORM_KHR
         */
        G8_B8R8_2PLANE_420_KHR,
        /**
         * VULKAN : VK_FORMAT_G8_B8_R8_3PLANE_422_UNORM_KHR
         */
        G8_B8_R8_3PLANE_422_KHR,
        /**
         * VULKAN : VK_FORMAT_G8_B8R8_2PLANE_422_UNORM_KHR
         */
        G8_B8R8_2PLANE_422_KHR,
        /**
         * VULKAN : VK_FORMAT_G8_B8_R8_3PLANE_444_UNORM_KHR
         */
        G8_B8_R8_3PLANE_444_KHR,
        /**
         * VULKAN : VK_FORMAT_R10X6_UNORM_PACK16_KHR
         */
        R10X6_KHR,
        /**
         * VULKAN : VK_FORMAT_R10X6G10X6_UNORM_2PACK16_KHR
         */
        R10X6G10X6_KHR,
        /**
         * VULKAN : VK_FORMAT_R10X6G10X6B10X6A10X6_UNORM_4PACK16_KHR
         */
        R10X6G10X6B10X6A10X6_KHR,
        /**
         * VULKAN : VK_FORMAT_G10X6B10X6G10X6R10X6_422_UNORM_4PACK16_KHR
         */
        G10X6B10X6G10X6R10X6_422_KHR,
        /**
         * VULKAN : VK_FORMAT_B10X6G10X6R10X6G10X6_422_UNORM_4PACK16_KHR
         */
        B10X6G10X6R10X6G10X6_422_KHR,
        /**
         * VULKAN : VK_FORMAT_G10X6_B10X6_R10X6_3PLANE_420_UNORM_3PACK16_KHR
         */
        G10X6_B10X6_R10X6_3PLANE_420_KHR,
        /**
         * VULKAN : VK_FORMAT_G10X6_B10X6R10X6_2PLANE_420_UNORM_3PACK16_KHR
         */
        G10X6_B10X6R10X6_2PLANE_420_KHR,
        /**
         * VULKAN : VK_FORMAT_G10X6_B10X6_R10X6_3PLANE_422_UNORM_3PACK16_KHR
         */
        G10X6_B10X6_R10X6_3PLANE_422_KHR,
        /**
         * VULKAN : VK_FORMAT_G10X6_B10X6R10X6_2PLANE_422_UNORM_3PACK16_KHR
         */
        G10X6_B10X6R10X6_2PLANE_422_KHR,
        /**
         * VULKAN : VK_FORMAT_G10X6_B10X6_R10X6_3PLANE_444_UNORM_3PACK16_KHR
         */
        G10X6_B10X6_R10X6_3PLANE_444_KHR,
        /**
         * VULKAN : VK_FORMAT_R12X4_UNORM_PACK16_KHR
         */
        R12X4_KHR,
        /**
         * VULKAN : VK_FORMAT_R12X4G12X4_UNORM_2PACK16_KHR
         */
        R12X4G12X4_KHR,
        /**
         * VULKAN : VK_FORMAT_R12X4G12X4B12X4A12X4_UNORM_4PACK16_KHR
         */
        R12X4G12X4B12X4A12X4_KHR,
        /**
         * VULKAN : VK_FORMAT_G12X4B12X4G12X4R12X4_422_UNORM_4PACK16_KHR
         */
        G12X4B12X4G12X4R12X4_422_KHR,
        /**
         * VULKAN : VK_FORMAT_B12X4G12X4R12X4G12X4_422_UNORM_4PACK16_KHR
         */
        B12X4G12X4R12X4G12X4_422_KHR,
        /**
         * VULKAN : VK_FORMAT_G12X4_B12X4_R12X4_3PLANE_420_UNORM_3PACK16_KHR
         */
        G12X4_B12X4_R12X4_3PLANE_420_KHR,
        /**
         * VULKAN : VK_FORMAT_G12X4_B12X4R12X4_2PLANE_420_UNORM_3PACK16_KHR
         */
        G12X4_B12X4R12X4_2PLANE_420_KHR,
        /**
         * VULKAN : VK_FORMAT_G12X4_B12X4_R12X4_3PLANE_422_UNORM_3PACK16_KHR
         */
        G12X4_B12X4_R12X4_3PLANE_422_KHR,
        /**
         * VULKAN : VK_FORMAT_G12X4_B12X4R12X4_2PLANE_422_UNORM_3PACK16_KHR
         */
        G12X4_B12X4R12X4_2PLANE_422_KHR,
        /**
         * VULKAN : VK_FORMAT_G12X4_B12X4_R12X4_3PLANE_444_UNORM_3PACK16_KHR
         */
        G12X4_B12X4_R12X4_3PLANE_444_KHR,
        /**
         * VULKAN : VK_FORMAT_G16B16G16R16_422_UNORM_KHR
         */
        G16B16G16R16_422_KHR,
        /**
         * VULKAN : VK_FORMAT_B16G16R16G16_422_UNORM_KHR
         */
        B16G16R16G16_422_KHR,
        /**
         * VULKAN : VK_FORMAT_G16_B16_R16_3PLANE_420_UNORM_KHR
         */
        G16_B16_R16_3PLANE_420_KHR,
        /**
         * VULKAN : VK_FORMAT_G16_B16R16_2PLANE_420_UNORM_KHR
         */
        G16_B16R16_2PLANE_420_KHR,
        /**
         * VULKAN : VK_FORMAT_G16_B16_R16_3PLANE_422_UNORM_KHR
         */
        G16_B16_R16_3PLANE_422_KHR,
        /**
         * VULKAN : VK_FORMAT_G16_B16R16_2PLANE_422_UNORM_KHR
         */
        G16_B16R16_2PLANE_422_KHR,
        /**
         * VULKAN : VK_FORMAT_G16_B16_R16_3PLANE_444_UNORM_KHR
         */
        G16_B16_R16_3PLANE_444_KHR,
        /**
         * VULKAN : VK_FORMAT_G8_B8R8_2PLANE_444_UNORM_EXT
         */
        G8_B8R8_2PLANE_444_EXT,
        /**
         * VULKAN : VK_FORMAT_G10X6_B10X6R10X6_2PLANE_444_UNORM_3PACK16_EXT
         */
        G10X6_B10X6R10X6_2PLANE_444_EXT,
        /**
         * VULKAN : VK_FORMAT_G12X4_B12X4R12X4_2PLANE_444_UNORM_3PACK16_EXT
         */
        G12X4_B12X4R12X4_2PLANE_444_EXT,
        /**
         * VULKAN : VK_FORMAT_G16_B16R16_2PLANE_444_UNORM_EXT
         */
        G16_B16R16_2PLANE_444_EXT,
        /**
         * VULKAN : VK_FORMAT_A4R4G4B4_UNORM_PACK16_EXT
         */
        A4R4G4B4_EXT,
        /**
         * VULKAN : VK_FORMAT_A4B4G4R4_UNORM_PACK16_EXT
         */
        A4B4G4R4_EXT,
        /**
         * VULKAN : VK_FORMAT_R16G16_S10_5_NV
         */
        R16G16_S10_5_NV,
        /**
         * VULKAN : VK_FORMAT_A1B5G5R5_UNORM_PACK16_KHR
         */
        A1B5G5R5_KHR,
        /**
         * VULKAN : VK_FORMAT_A8_UNORM_KHR
         */
        A8_KHR,
        /**
         * DXGI : DXGI_FORMAT_UNKNOWN
         * VULKAN : VK_FORMAT_UNDEFINED
         */
        UNKNOWN,
        /**
         * DXGI : DXGI_FORMAT_R32G8X24_TYPELESS
         */
        R32G8X24,
        /**
         * DXGI : DXGI_FORMAT_D32_FLOAT_S8X24_UINT
         */
        D32_FLOAT_S8X24,
        /**
         * DXGI : DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS
         */
        R32_FLOAT_X8X24,
        /**
         * DXGI : DXGI_FORMAT_X32_TYPELESS_G8X24_UINT
         */
        X32_TYPELESS_G8X24,
        /**
         * DXGI : DXGI_FORMAT_R10G10B10A2_TYPELESS
         */
        R10G10B10A2,
        /**
         * DXGI : DXGI_FORMAT_R11G11B10_FLOAT
         */
        R11G11B10,
        /**
         * DXGI : DXGI_FORMAT_R24G8_TYPELESS
         */
        R24G8,
        /**
         * DXGI : DXGI_FORMAT_D24_UNORM_S8_UINT
         */
        D24_UNORM_S8,
        /**
         * DXGI : DXGI_FORMAT_R24_UNORM_X8_TYPELESS
         */
        R24_UNORM_X8,
        /**
         * DXGI : DXGI_FORMAT_X24_TYPELESS_G8_UINT
         */
        X24_TYPELESS_G8,
        /**
         * DXGI : DXGI_FORMAT_R1_UNORM
         */
        R1,
        /**
         * DXGI : DXGI_FORMAT_R9G9B9E5_SHAREDEXP
         */
        R9G9B9E5_SHAREDEXP,
        /**
         * DXGI : DXGI_FORMAT_R8G8_B8G8_UNORM
         */
        R8G8_B8G8,
        /**
         * DXGI : DXGI_FORMAT_G8R8_G8B8_UNORM
         */
        G8R8_G8B8,
        /**
         * DXGI : DXGI_FORMAT_BC1_TYPELESS
         */
        BC1,
        /**
         * DXGI : DXGI_FORMAT_B8G8R8X8_UNORM
         */
        B8G8R8X8,
        /**
         * DXGI : DXGI_FORMAT_R10G10B10_XR_BIAS_A2_UNORM
         */
        R10G10B10_XR_BIAS_A2,
        /**
         * DXGI : DXGI_FORMAT_BC6H_UF16
         */
        BC6H_UF16,
        /**
         * DXGI : DXGI_FORMAT_BC6H_SF16
         */
        BC6H_SF16,
        /**
         * DXGI : DXGI_FORMAT_AYUV
         */
        AYUV,
        /**
         * DXGI : DXGI_FORMAT_Y410
         */
        Y410,
        /**
         * DXGI : DXGI_FORMAT_Y416
         */
        Y416,
        /**
         * DXGI : DXGI_FORMAT_NV12
         */
        NV12,
        /**
         * DXGI : DXGI_FORMAT_P010
         */
        P010,
        /**
         * DXGI : DXGI_FORMAT_P016
         */
        P016,
        /**
         * DXGI : DXGI_FORMAT_420_OPAQUE
         */
        _420_OPAQUE,
        /**
         * DXGI : DXGI_FORMAT_YUY2
         */
        YUY2,
        /**
         * DXGI : DXGI_FORMAT_Y210
         */
        Y210,
        /**
         * DXGI : DXGI_FORMAT_Y216
         */
        Y216,
        /**
         * DXGI : DXGI_FORMAT_NV11
         */
        NV11,
        /**
         * DXGI : DXGI_FORMAT_AI44
         */
        AI44,
        /**
         * DXGI : DXGI_FORMAT_IA44
         */
        IA44,
        /**
         * DXGI : DXGI_FORMAT_P8
         */
        P8,
        /**
         * DXGI : DXGI_FORMAT_A8P8
         */
        A8P8,
        /**
         * DXGI : DXGI_FORMAT_P208
         */
        P208,
        /**
         * DXGI : DXGI_FORMAT_V208
         */
        V208,
        /**
         * DXGI : DXGI_FORMAT_V408
         */
        V408,
        /**
         * DXGI : DXGI_FORMAT_SAMPLER_FEEDBACK_MIN_MIP_OPAQUE
         */
        SAMPLER_FEEDBACK_MIN_MIP_OPAQUE,
        /**
         * DXGI : DXGI_FORMAT_SAMPLER_FEEDBACK_MIP_REGION_USED_OPAQUE
         */
        SAMPLER_FEEDBACK_MIP_REGION_USED_OPAQUE,
	};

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
		R1,
		A8,
		R8,
		R8G8,
		R16,
		R24G8,
		R32,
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

		/**
		 * @brief All integer values (signed and unsigned).
		 */
		INT_ALL = UINT | SINT,
		/**
		 * @brief All normalized integer values (signed and unsigned).
		 */
		NORM_ALL = UNORM | SNORM,
		/**
		 * @brief All numeric values (integers, normalized integers, float and sRGB).
		 */
		NUMERIC_ALL = INT_ALL | NORM_ALL | FLOAT | SRGB,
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
			 * The type of values stored by this format (floats/integers/normalized/depth+stencil/typeless a.k.a. any).
			 */
			ValueTypeFlags TypeCompatibility{ ValueTypeFlags::MAX };

			// Runtime per-API fields, can be set using SetSupportInfo and reset with ResetSupportInfo to indicate lack of support in a specific IGraphicsService implementation.
			std::optional<SupportInfo> RuntimeAPIInfo;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCE_FORMAT_H