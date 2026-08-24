#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_DXGI_DXGI_VERSION_H
#define EARENDIL_PLUGINS_D3D12_GAL_DXGI_DXGI_VERSION_H

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif

// Source : https://github.com/toivjon/dxgi-sandbox/blob/master/dxgi-factories/main.cpp
// IDXGIFactory  : Minimum not specified.
// IDXGIFactory1 : Minimum Windows 7.
// IDXGIFactory2 : Minimum Windows 7 with platform update.
// IDXGIFactory3 : Minimum Windows 8.1.
// IDXGIFactory4 : Minimum not specified (Windows 8.1?)
// IDXGIFactory5 : Minimum not specified (Windows 8.1?)
// IDXGIFactory6 : Minimum Windows 10 (1803)
// IDXGIFactory7 : Minimum Windows 10 (1809)

// Here is a list of features that are currently available with DXGI factories.
//
//	 1. Enumerate and track changes in the list of available display adapters.
//		- EnumAdapterByGpuPreference
//		- EnumAdapterByLuid
//		- EnumAdapters
//		- EnumAdapters1
//		- EnumWarpAdapter
//		- RegisterAdaptersChangedEvent
//		- UnregisterAdaptersChangedEvent
//   2. Create swap chains.
//		- CreateSwapChain
//		- CreateSwapChainForComposition
//		- CreateSwapChainForCoreWindow
//		- CreateSwapChainForHwnd
//   3. Associate window with DXGI.
//		- GetWindowAssociation
//		- MakeWindowAssociation
//   4. Register occlusion event listeners.
//      - RegisterOcclusionStatusEvent
//		- RegisterOcclusionStatusWindow
//		- UnregisterOcclusionStatus
//   5. Query and trace state about the stereographic mode support.
//		- IsWindowedStereoEnabled
//		- RegisterStereoStatusWindow
//		- UnregisterStereoStatus
//   6. Create a software display adapter from an external DLL.
//		- CreateSoftwareAdapter
//	 7. Check the supported features (currently only tearing support).
//		- CheckFeatureSupport
//   8. Get the LUID of the adapter owning the given shared resource.
//		- GetSharedResourceAdapterLuid
//	 9. Get the flag that was used when the DXGI factory was created.
//		- GetCreationFlags

/**
 * \brief This macro represents the maximum available DXGI version to compile against. It doesn't correspond
 * to the maximum available DXGI version available on the client's computer.
 * It is an integer corresponding to the DXGI 1.X sub-version.
 * 0 = DXGI 1.0
 * 1 = DXGI 1.1
 * etc.
 *
 * We know safely that at least DXGI 1.1 is present (1.0 and 1.1 both using <dxgi.h>).
 */
#define DXGI_MAX_VERSION 1
#include <dxgi.h> // IDXGIFactory, IDXGIFactory1

#if defined(__cpp_lib_has_include) || defined(__has_include)

#if __has_include(<dxgi1_2.h>)
#undef DXGI_MAX_VERSION
#define DXGI_MAX_VERSION 2
#include <dxgi1_2.h> // IDXGIFactory2
#endif

#if __has_include(<dxgi1_3.h>)
#undef DXGI_MAX_VERSION
#define DXGI_MAX_VERSION 3
#include <dxgi1_3.h> // IDXGIFactory3
#endif

#if __has_include(<dxgi1_4.h>)
#undef DXGI_MAX_VERSION
#define DXGI_MAX_VERSION 4
#include <dxgi1_4.h> // IDXGIFactory4
#endif

#if __has_include(<dxgi1_5.h>)
#undef DXGI_MAX_VERSION
#define DXGI_MAX_VERSION 5
#include <dxgi1_5.h> // IDXGIFactory5
#endif

#if __has_include(<dxgi1_6.h>)
#undef DXGI_MAX_VERSION
#define DXGI_MAX_VERSION 6
#include <dxgi1_6.h> // IDXGIFactory6, IDXGIFactory7
#endif

#endif // defined(__cpp_lib_has_include) || defined(__has_include)

#endif // EARENDIL_PLUGINS_D3D12_GAL_DXGI_DXGI_VERSION_H