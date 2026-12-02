#include "D3D12CommandList.h"

#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_ERROR, LOG_ERROR_BREAK
#include <common/Utils_Windows.h> // GetLastErrorCodeString

#include <graphics/commands/types/CommandInsertDebugMarker.h> // CommandInsertDebugMarker


using namespace Earendil::D3D12GAL;
using namespace Earendil::Graphics;
using namespace Earendil::Graphics::Commands;

D3D12DirectCommandList::D3D12DirectCommandList(ID3D12Device& Device, D3D12CommandBufferAllocator& InitialAllocator, bool ImmediateExecution, bool ProfilingMarkers, std::underlying_type_t<Earendil::Graphics::ExecutionDomain> DomainRestrictionMask) noexcept : D3D12CommandListCommon<Earendil::Graphics::IDirectCommandList>(Device, InitialAllocator, ImmediateExecution, ProfilingMarkers, DomainRestrictionMask)
{
}


void D3D12DirectCommandList::ExecuteBundledCommandList(IBundledCommandList *TargetCommandList)
{
	ASSERT_N_EQUAL(TargetCommandList, nullptr);
	ASSERT(TargetCommandList->IsClosed());
	// TODO : what to do in non-immediate/deferred case
	ASSERT_N_EQUAL(CommandList, nullptr);

	if (TargetCommandList->GetCommandCount() == 0)
	{
		return;
	}

	D3D12BundledCommandList *bundle{ reinterpret_cast<D3D12BundledCommandList*>(TargetCommandList) };
	CommandList->ExecuteBundle(bundle->GetD3D12CommandList());
}

D3D12BundledCommandList::D3D12BundledCommandList(ID3D12Device& Device, D3D12CommandBufferAllocator& InitialAllocator, bool ImmediateExecution, bool ProfilingMarkers, std::underlying_type_t<Earendil::Graphics::ExecutionDomain> DomainRestrictionMask) noexcept : D3D12CommandListCommon<Earendil::Graphics::IBundledCommandList>(Device, InitialAllocator,ImmediateExecution, ProfilingMarkers, DomainRestrictionMask)
{
}
