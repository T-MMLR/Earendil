#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_D3D12_UTILS_H
#define EARENDIL_PLUGINS_D3D12_GAL_D3D12_UTILS_H

#include <common/Asserts.h> // UNREACHEABLE
#include <common/IncludeBeforeWindowsHeaders.h>

#include <d3dcommon.h> // D3D_FEATURE_LEVEL
#include <directx/d3d12.h> // D3D12_COMMAND_LIST_TYPE

#include <array> // std::array, std::to_array

namespace Earendil::D3D12GAL
{
	// Start from the highest feature level
	constexpr auto D3D12_FEATURE_LEVELS{ std::to_array<::D3D_FEATURE_LEVEL>({::D3D_FEATURE_LEVEL_12_2, ::D3D_FEATURE_LEVEL_12_1, ::D3D_FEATURE_LEVEL_12_0}) };
	constexpr ::D3D_FEATURE_LEVEL DEFAULT_D3D12_FEATURE_LEVEL{ ::D3D_FEATURE_LEVEL_12_0 };
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_D3D12_UTILS_H