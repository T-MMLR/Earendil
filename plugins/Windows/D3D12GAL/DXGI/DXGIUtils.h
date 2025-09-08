#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_DXGI_DXGI_UTILS_H
#define EARENDIL_PLUGINS_D3D12_GAL_DXGI_DXGI_UTILS_H

#include <graphics/ISwapChain.h> // SwapChainCreationSettings
#include <app/IPlatformApplication.h> // WindowHandle

#include "DXGIVersion.h" // DXGI_SWAP_CHAIN_DESC

namespace Earendil::D3D12GAL
{
	// Utility functions
	DXGI_SWAP_CHAIN_DESC SwapChainCreationSettingsToDXGI(const Earendil::Graphics::SwapChainCreationSettings& Settings, Earendil::App::WindowHandle Window);
	DXGI_SWAP_CHAIN_DESC1 SwapChainCreationSettingsToDXGI1(const Earendil::Graphics::SwapChainCreationSettings& Settings);
	DXGI_SWAP_CHAIN_FULLSCREEN_DESC SwapChainCreationSettingsToDXGI_SWAP_CHAIN_FULLSCREEN_DESC(const Earendil::Graphics::SwapChainCreationSettings& Settings);
	DXGI_MODE_DESC SwapChainCreationSettingsToDXGI_MODE_DESC(const Earendil::Graphics::SwapChainCreationSettings& Settings);
	constexpr DXGI_MODE_SCALING SwapChainScalingModeToDXGI_MODE_SCALING(Earendil::Graphics::SwapChainScalingMode Mode);
#if DXGI_MAX_VERSION >= 2
	constexpr DXGI_SCALING SwapChainScalingModeToDXGI_SCALING(Earendil::Graphics::SwapChainScalingMode Mode);
	constexpr DXGI_ALPHA_MODE SwapChainAlphaModeToDXGI_ALPHA_MODE(Earendil::Graphics::SwapChainAlphaMode Mode);
#endif
	constexpr DXGI_SWAP_EFFECT SwapChainPresentTypeToDXGI_SWAP_EFFECT(Earendil::Graphics::SwapChainPresentType PresentType);
	constexpr ::UINT SwapChainCreationFlagsToDXGI_SWAP_CHAIN_FLAG(std::underlying_type_t<Earendil::Graphics::SwapChainCreationFlags> Flags);
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_DXGI_DXGI_UTILS_H