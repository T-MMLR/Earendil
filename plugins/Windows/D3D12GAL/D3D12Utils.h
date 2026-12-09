#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_D3D12_UTILS_H
#define EARENDIL_PLUGINS_D3D12_GAL_D3D12_UTILS_H

#include <common/Asserts.h> // UNREACHEABLE, ASSERT_DEBUG
#include <common/Bitflag.h> // HasFlag
#include <graphics/commands/CommandCommon.h> // ExecutionDomain
#include <graphics/resources/ResourceCreationDesc.h> // SubResourceRange
#include <graphics/synchronization/SynchronizationCommon.h> // StageSynchronizationFlags
#include <common/IncludeBeforeWindowsHeaders.h>

#include <d3dcommon.h> // D3D_FEATURE_LEVEL
#include <directx/d3d12.h> // D3D12_COMMAND_LIST_TYPE

#include <array> // std::array, std::to_array
#include <limits> // std::numeric_limits

namespace Earendil::D3D12GAL
{
	// Start from the highest feature level
	constexpr auto D3D12_FEATURE_LEVELS{ std::to_array<::D3D_FEATURE_LEVEL>({::D3D_FEATURE_LEVEL_12_2, ::D3D_FEATURE_LEVEL_12_1, ::D3D_FEATURE_LEVEL_12_0}) };
	constexpr ::D3D_FEATURE_LEVEL DEFAULT_D3D12_FEATURE_LEVEL{ ::D3D_FEATURE_LEVEL_12_0 };

	constexpr ::D3D12_COMMAND_LIST_TYPE GetCommandListTypeByDomainRestriction(std::underlying_type_t<Earendil::Graphics::ExecutionDomain> DomainRestrictionMask)
	{
		using namespace Earendil::Graphics;

		// Domains is either a required domain union (deferred command list) or a ahead of time restriction (immediate). Pick the narrowest, least capable queue type that covers it
		if (HasFlag(DomainRestrictionMask, ExecutionDomain::GRAPHICS))
		{
			return ::D3D12_COMMAND_LIST_TYPE_DIRECT;
		}
		if (HasFlag(DomainRestrictionMask, ExecutionDomain::COMPUTE) || HasFlag(DomainRestrictionMask, ExecutionDomain::MACHINE_LEARNING) || HasFlag(DomainRestrictionMask, ExecutionDomain::OPTICAL_FLOW))
		{
			return ::D3D12_COMMAND_LIST_TYPE_COMPUTE;
		}
		if (HasFlag(DomainRestrictionMask, ExecutionDomain::TRANSFER))
		{
			return ::D3D12_COMMAND_LIST_TYPE_COPY;
		}

		// In case of NONE : domain-agnostic commands only
		return ::D3D12_COMMAND_LIST_TYPE_DIRECT;
	}

	constexpr bool SubResourceRangeToD3D12ValueTruncated(const Earendil::Graphics::Resources::SubResourceRange& SubResource)
	{
		// Assume SubResourceRange will always use a larger or same size type (std::size_t VS UINT)
		const std::size_t max_d3d12_value{ std::numeric_limits<decltype(::D3D12_BARRIER_SUBRESOURCE_RANGE::IndexOrFirstMipLevel)>::max() };

		return SubResource.BaseMipIndex > max_d3d12_value
			|| SubResource.NumMipLevels > max_d3d12_value
			|| SubResource.BaseArrayIndex > max_d3d12_value
			|| SubResource.NumArraySlices > max_d3d12_value
			|| SubResource.BasePlaneIndex > max_d3d12_value
			|| SubResource.NumPlanes > max_d3d12_value;
	}

	/**
	 * @brief Converts a SubResourceRange to the corresponding D3D12 D3D12_BARRIER_SUBRESOURCE_RANGE representation.
	 * 
	 * Since D3D12 uses UINT (32 bits unsigned int), and SubResourceRange uses std::size_t (64 bits unsigned integers), there may be a truncation of the values.
	 * Please check first with the function SubResourceRangeToD3D12ValueTruncated.
	 * @param SubResource The subresource range to convert.
	 * @return The corresponding D3D12_BARRIER_SUBRESOURCE_RANGE.
	 */
	constexpr ::D3D12_BARRIER_SUBRESOURCE_RANGE SubResourceRangeToD3D12_BARRIER_SUBRESOURCE_RANGE(const Earendil::Graphics::Resources::SubResourceRange& SubResource)
	{
		return ::D3D12_BARRIER_SUBRESOURCE_RANGE{
			.IndexOrFirstMipLevel = static_cast<::UINT>(SubResource.BaseMipIndex),
			.NumMipLevels = static_cast<::UINT>(SubResource.NumMipLevels),
			.FirstArraySlice = static_cast<::UINT>(SubResource.BaseArrayIndex),
			.NumArraySlices = static_cast<::UINT>(SubResource.NumArraySlices),
			.FirstPlane = static_cast<::UINT>(SubResource.BasePlaneIndex),
			.NumPlanes = static_cast<::UINT>(SubResource.NumPlanes)
		};
	}

	constexpr ::D3D12_BARRIER_SYNC StageSynchronizationToD3D12_BARRIER_SYNC(Earendil::Graphics::StageSynchronizationFlags Stage)
	{
		switch (Stage)
		{
		default:
			UNREACHEABLE();
			return {};
		}
	}
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_D3D12_UTILS_H