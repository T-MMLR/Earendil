#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_DXGI_DXGI_UTILS_H
#define EARENDIL_PLUGINS_D3D12_GAL_DXGI_DXGI_UTILS_H

#include <graphics/ISwapChain.h> // SwapChainCreationSettings, MonitorRotation
#include <graphics/ResourceFormat.h> // ResourceFormat, ResourceFormatLayout, ResourceFormatValueFlags
#include <graphics/WindowManagement.h> // WindowHandle
#include <common/Result.h> // Result

#include "DXGIVersion.h" // DXGI_SWAP_CHAIN_DESC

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
#endif
	[[nodiscard]] Earendil::Graphics::DisplayMode DXGI_MODE_DESCToDisplayMode(DXGI_MODE_DESC Desc);
	[[nodiscard]] constexpr DXGI_SWAP_EFFECT SwapChainPresentTypeToDXGI_SWAP_EFFECT(Earendil::Graphics::SwapChainPresentType PresentType);
	[[nodiscard]] constexpr ::UINT SwapChainCreationFlagsToDXGI_SWAP_CHAIN_FLAG(std::underlying_type_t<Earendil::Graphics::SwapChainCreationFlags> Flags);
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
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_DXGI_DXGI_UTILS_H