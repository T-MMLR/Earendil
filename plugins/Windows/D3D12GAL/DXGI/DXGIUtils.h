#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_DXGI_DXGI_UTILS_H
#define EARENDIL_PLUGINS_D3D12_GAL_DXGI_DXGI_UTILS_H

#include <common/Asserts.h> // UNREACHEABLE, ASSERT
#include <common/Result.h> // Result
#include <graphics/ISwapChain.h> // SwapChainCreationSettings, MonitorRotation
#include <graphics/ResourceFormat.h> // ResourceFormat, ResourceFormatLayout, ResourceFormatValueFlags
#include <graphics/IPlatformWindow.h> // WindowHandle
#include <graphics/ColorSpace.h> // ColorSpace
#include <graphics/Multisample.h> // MultisampleDesc

#include "DXGIVersion.h" // DXGI_SWAP_CHAIN_DESC

#include <optional> // std::optional, std::nullopt

namespace Earendil::D3D12GAL
{
	// Utility functions
	[[nodiscard]] DXGI_SWAP_CHAIN_DESC SwapChainCreationSettingsToDXGI(const Earendil::Graphics::SwapChainCreationSettings& Settings, Earendil::Graphics::WindowHandle Window);
	[[nodiscard]] DXGI_SWAP_CHAIN_DESC1 SwapChainCreationSettingsToDXGI1(const Earendil::Graphics::SwapChainCreationSettings& Settings);
	[[nodiscard]] DXGI_SWAP_CHAIN_FULLSCREEN_DESC SwapChainCreationSettingsToDXGI_SWAP_CHAIN_FULLSCREEN_DESC(const Earendil::Graphics::SwapChainCreationSettings& Settings);
	[[nodiscard]] DXGI_MODE_DESC SwapChainCreationSettingsToDXGI_MODE_DESC(const Earendil::Graphics::SwapChainCreationSettings& Settings);
	[[nodiscard]] Earendil::Result<DXGI_FORMAT, std::string> ResourceFormatToDXGI_FORMAT(const Earendil::Graphics::ResourceFormat& Format);
	[[nodiscard]] Earendil::Result<DXGI_FORMAT, std::string> ResourceFormatToDXGI_FORMAT(Earendil::Graphics::ResourceFormatLayout Format, Earendil::Graphics::ResourceFormatValueFlags ValueType);
	[[nodiscard]] constexpr DXGI_MODE_SCALING SwapChainScalingModeToDXGI_MODE_SCALING(Earendil::Graphics::SwapChainScalingMode Mode);
	[[nodiscard]] constexpr Earendil::Graphics::ScanlineMode DXGI_MODE_SCANLINE_ORDERToScanlineMode(DXGI_MODE_SCANLINE_ORDER Order);
#if DXGI_MAX_VERSION >= 2
	[[nodiscard]] constexpr DXGI_SCALING SwapChainScalingModeToDXGI_SCALING(Earendil::Graphics::SwapChainScalingMode Mode);
	[[nodiscard]] constexpr DXGI_ALPHA_MODE SwapChainAlphaModeToDXGI_ALPHA_MODE(Earendil::Graphics::SwapChainAlphaMode Mode);
	[[nodiscard]] Earendil::Graphics::DisplayMode DXGI_MODE_DESC1ToDisplayMode(DXGI_MODE_DESC1 Desc);
	[[nodiscard]] DXGI_MODE_DESC1 DisplayModeToDXGI_MODE_DESC1(const Earendil::Graphics::DisplayMode& Mode);
#endif
	[[nodiscard]] Earendil::Graphics::DisplayMode DXGI_MODE_DESCToDisplayMode(DXGI_MODE_DESC Desc);
	[[nodiscard]] DXGI_MODE_DESC DisplayModeToDXGI_MODE_DESC(const Earendil::Graphics::DisplayMode& Mode);
	[[nodiscard]] constexpr DXGI_SWAP_EFFECT SwapChainPresentTypeToDXGI_SWAP_EFFECT(Earendil::Graphics::SwapChainPresentType PresentType);
	[[nodiscard]] constexpr ::UINT SwapChainCreationFlagsToDXGI_SWAP_CHAIN_FLAG(std::underlying_type_t<Earendil::Graphics::SwapChainCreationFlags> Flags)
	{
		using Earendil::Graphics::SwapChainCreationFlags;
		::UINT dxgi_flags{ 0u };

		if (HasFlag(Flags, SwapChainCreationFlags::ALLOW_TEARING_IF_SUPPORTED))
		{
			dxgi_flags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
		}

		if (HasFlag(Flags, SwapChainCreationFlags::NO_FULLSCREEN_ROTATION))
		{
			dxgi_flags |= DXGI_SWAP_CHAIN_FLAG_NONPREROTATED;
		}

		if (HasFlag(Flags, SwapChainCreationFlags::ALLOW_CHANGE_FULLSCREEN_STATE))
		{
			dxgi_flags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
		}

		if (HasFlag(Flags, SwapChainCreationFlags::USE_HARDWARE_PROTECTION))
		{
			// DXGI_SWAP_CHAIN_FLAG_HW_PROTECTED can only be used with DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL
			// Checked in SwapChainCreationSettingsToDXGI and SwapChainCreationSettingsToDXGI1
			dxgi_flags |= DXGI_SWAP_CHAIN_FLAG_RESTRICTED_CONTENT | DXGI_SWAP_CHAIN_FLAG_HW_PROTECTED;
		}

		if (HasFlag(Flags, SwapChainCreationFlags::DISALLOW_DUPLICATION))
		{
			dxgi_flags |= DXGI_SWAP_CHAIN_FLAG_DISPLAY_ONLY;
		}

		if (HasFlag(Flags, SwapChainCreationFlags::WAIT_FOR_PRESENT))
		{
			dxgi_flags |= DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
		}

		if (HasFlag(Flags, SwapChainCreationFlags::OVERLAY))
		{
			dxgi_flags |= DXGI_SWAP_CHAIN_FLAG_FOREGROUND_LAYER;
		}

		return dxgi_flags;
	}

	[[nodiscard]] constexpr DXGI_MODE_ROTATION MonitorRotationToDXGI_MODE_ROTATION(Earendil::Graphics::MonitorRotation Rotation)
	{
		switch (Rotation)
		{
		case Earendil::Graphics::MonitorRotation::ROTATION_IDENTITY:
			return DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_IDENTITY;
		case Earendil::Graphics::MonitorRotation::ROTATION_90_DEG_CLOCKWISE:
			return DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_ROTATE90;
		case Earendil::Graphics::MonitorRotation::ROTATION_180_DEG_CLOCKWISE:
			return DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_ROTATE180;
		case Earendil::Graphics::MonitorRotation::ROTATION_270_DEG_CLOCKWISE:
			return DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_ROTATE270;
		default:
			UNREACHEABLE();
			return DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_IDENTITY;
		}
	}

	[[nodiscard]] constexpr Earendil::Graphics::MonitorRotation DXGI_MODE_ROTATIONToMonitorRotation(DXGI_MODE_ROTATION Rotation)
	{
		switch (Rotation)
		{
		case DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_IDENTITY:
			return Earendil::Graphics::MonitorRotation::ROTATION_IDENTITY;
		case DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_ROTATE90:
			return Earendil::Graphics::MonitorRotation::ROTATION_90_DEG_CLOCKWISE;
		case DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_ROTATE180:
			return Earendil::Graphics::MonitorRotation::ROTATION_180_DEG_CLOCKWISE;
		case DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_ROTATE270:
			return Earendil::Graphics::MonitorRotation::ROTATION_270_DEG_CLOCKWISE;
		default:
			UNREACHEABLE();
			return Earendil::Graphics::MonitorRotation::ROTATION_IDENTITY;
		}
	}

	[[nodiscard]] constexpr std::optional<Earendil::Graphics::ColorSpace> DXGI_COLOR_SPACE_TYPEToColorSpace(DXGI_COLOR_SPACE_TYPE ColorSpaceType)
	{
		switch (ColorSpaceType)
		{
		case DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709:
			return Earendil::Graphics::ColorSpace::SRGB;
		// This is what windows uses for compositing, ideal HDR format
		case DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709:
			return Earendil::Graphics::ColorSpace::SCRGB;
		// You can't create a Ycbcr render target or swap chain backbuffer. You can decode a video to a surface of this space or use it as a shader resource.
		// Check with IDXGISwapChain3::CheckColorSpaceSupport for OS support.
		// If supported (with the DXGI_SWAP_CHAIN_COLOR_SPACE_SUPPORT_FLAG_PRESENT flag), then you can present an RGB buffer and it will automatically be converted to Ycbcr.
		case DXGI_COLOR_SPACE_YCBCR_FULL_G22_NONE_P709_X601:
			return Earendil::Graphics::ColorSpace::YCBCR;
		case DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P2020:
			return Earendil::Graphics::ColorSpace::SRGB_REC_2020;
		// ST.2084 PQ
		case DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020:
			return Earendil::Graphics::ColorSpace::HDR10_REC_2020;
		// The _STUDIO_ (instead of _FULL_) variants are for video content. Value range is usually [16 ; 235].
		// Values outside of that range are considered super black and super white. Not needed here.
		default:
			return std::nullopt;
		}
	}

	[[nodiscard]] constexpr bool DXGI_COLOR_SPACE_TYPEIsHDR(DXGI_COLOR_SPACE_TYPE ColorSpaceType)
	{
		switch (ColorSpaceType)
		{
		// HDR10 (PQ + BT.2020)	
		case DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020:
		// Studio variant
		case DXGI_COLOR_SPACE_RGB_STUDIO_G2084_NONE_P2020:
		// YCbCr variant
		case DXGI_COLOR_SPACE_YCBCR_STUDIO_G2084_LEFT_P2020:
		// YCbCr variant
		case DXGI_COLOR_SPACE_YCBCR_STUDIO_G2084_TOPLEFT_P2020:
		// YCbCr HLG curve
		case DXGI_COLOR_SPACE_YCBCR_STUDIO_GHLG_TOPLEFT_P2020:
		// YCbCr HLG curve
		case DXGI_COLOR_SPACE_YCBCR_FULL_GHLG_TOPLEFT_P2020:
			return true;
		default:
			return false;
		}
	}

	/**
	 * Checks whether the color space supports Wide Color Gamut (but not HDR).
	 * Usually : BT.2020 primaries but non-HDR transfer functions (regular gamma).
	 * @param ColorSpaceType 
	 * @return 
	 */
	[[nodiscard]] constexpr bool DXGI_COLOR_SPACE_TYPEIsWCG_SDR(DXGI_COLOR_SPACE_TYPE ColorSpaceType)
	{
		switch (ColorSpaceType)
		{
		// SDR WCG BT.2020 primaries, gamma 2.2
		case DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P2020:
		// Studio variant
		case DXGI_COLOR_SPACE_RGB_STUDIO_G22_NONE_P2020:
		// Studio variant, gamma 2.4
		case DXGI_COLOR_SPACE_RGB_STUDIO_G24_NONE_P2020:
		// YCbCr, gamma 2.2
		case DXGI_COLOR_SPACE_YCBCR_FULL_G22_LEFT_P2020:
		// YCbCr, studio, gamma 2.2
		case DXGI_COLOR_SPACE_YCBCR_STUDIO_G22_LEFT_P2020:
		// YCbCr, studio, gamma 2.4
		case DXGI_COLOR_SPACE_YCBCR_STUDIO_G24_LEFT_P2020:
		// YCbCr, studio, gamma 2.4
		case DXGI_COLOR_SPACE_YCBCR_STUDIO_G24_TOPLEFT_P2020:
			return true;
		default:
			return false;
		}
	}

	/**
	 * Checks whether the color space supports Wide Color Gamut (HDR or SDR).
	 * Usually : BT.2020 primaries.
	 * @param ColorSpaceType
	 * @return
	 */
	[[nodiscard]] constexpr bool DXGI_COLOR_SPACE_TYPEIsWCG_Any(DXGI_COLOR_SPACE_TYPE ColorSpaceType)
	{
		// DXGI HDR color spaces all use a wider color gamut (HDR10 : BT.2020)
		if (DXGI_COLOR_SPACE_TYPEIsHDR(ColorSpaceType))
		{
			return true;
		}
		return DXGI_COLOR_SPACE_TYPEIsWCG_SDR(ColorSpaceType);
	}

	[[nodiscard]] constexpr DXGI_SAMPLE_DESC MultisampleDescToDXGI_SAMPLE_DESC(const Earendil::Graphics::MultisampleDesc& Desc)
	{
		ASSERT(Desc.IsValid());

		return DXGI_SAMPLE_DESC{
			.Count = static_cast<::UINT>(Desc.Samples),
			.Quality = static_cast<::UINT>(Desc.Quality)
		};
	}
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_DXGI_DXGI_UTILS_H