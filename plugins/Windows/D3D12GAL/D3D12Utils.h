#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_D3D12_UTILS_H
#define EARENDIL_PLUGINS_D3D12_GAL_D3D12_UTILS_H

#include <common/Asserts.h> // UNREACHEABLE
#include <common/Bitflag.h> // HasFlag
#include <graphics/commands/CommandCommon.h> // ExecutionDomain
#include <common/IncludeBeforeWindowsHeaders.h>

#include <d3dcommon.h> // D3D_FEATURE_LEVEL
#include <directx/d3d12.h> // D3D12_COMMAND_LIST_TYPE

#include <array> // std::array, std::to_array

namespace Earendil::D3D12GAL
{
	// Start from the highest feature level
	constexpr auto D3D12_FEATURE_LEVELS{ std::to_array<::D3D_FEATURE_LEVEL>({::D3D_FEATURE_LEVEL_12_2, ::D3D_FEATURE_LEVEL_12_1, ::D3D_FEATURE_LEVEL_12_0}) };
	constexpr ::D3D_FEATURE_LEVEL DEFAULT_D3D12_FEATURE_LEVEL{ ::D3D_FEATURE_LEVEL_12_0 };

	constexpr ::D3D12_COMMAND_LIST_TYPE GetCommandListTypeByDomainRestriction(std::underlying_type_t<Earendil::Graphics::ExecutionDomain> DomainRestrictionMask)
	{
		using namespace Earendil::Graphics;

		ASSERT(FlagsCount<Earendil::Graphics::ExecutionDomain>(DomainRestrictionMask) > 0);


		if (HasFlag(DomainRestrictionMask, ExecutionDomain::GRAPHICS))
		{
			return ::D3D12_COMMAND_LIST_TYPE_DIRECT;
		}
		else if (HasFlag(DomainRestrictionMask, ExecutionDomain::COMPUTE) || HasFlag(DomainRestrictionMask, ExecutionDomain::MACHINE_LEARNING) || HasFlag(DomainRestrictionMask, ExecutionDomain::OPTICAL_FLOW))
		{
			return ::D3D12_COMMAND_LIST_TYPE_COMPUTE;
		}
		else if (HasFlag(DomainRestrictionMask, ExecutionDomain::TRANSFER))
		{
			return ::D3D12_COMMAND_LIST_TYPE_COPY;
		}

		return ::D3D12_COMMAND_LIST_TYPE_DIRECT;
	}
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_D3D12_UTILS_H