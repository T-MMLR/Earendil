#include "D3D12CommandList.h"


using namespace Earendil::D3D12GAL;
using namespace Earendil::Graphics;
using namespace Earendil::Graphics::Commands;

D3D12DirectCommandList::D3D12DirectCommandList(D3D12GraphicsLogicalDevice& Device, D3D12CommandBufferAllocator& InitialAllocator, bool ImmediateExecution, bool ProfilingMarkers, std::underlying_type_t<Earendil::Graphics::ExecutionDomain> DomainRestrictionMask) noexcept : D3D12CommandListCommon<Earendil::Graphics::IDirectCommandList>(Device, InitialAllocator, ImmediateExecution, ProfilingMarkers, DomainRestrictionMask)
{
}


void D3D12DirectCommandList::ExecuteBundledCommandList(IBundledCommandList *TargetCommandList)
{
	ASSERT_N_EQUAL(TargetCommandList, nullptr);
	ASSERT(TargetCommandList->IsClosed());

	if (!IsImmediate() && !CommandList)
	{
		// If in non-immediate/deferred execution mode, the execution domain is obtained from the recorded commands
		auto execution_domains{ GetRecordedExecutionDomains() };
		ASSERT(FlagsCount<Earendil::Graphics::ExecutionDomain>(execution_domains) > 0);
		InitializeD3D12CommandList(execution_domains);
	}

	ASSERT_N_EQUAL(CommandList, nullptr);

	if (TargetCommandList->GetCommandCount() == 0)
	{
		return;
	}

	D3D12BundledCommandList *const bundle{ reinterpret_cast<D3D12BundledCommandList*>(TargetCommandList) };
	ID3D12GraphicsCommandList* const bundle_command_list{ bundle->GetD3D12CommandList() };
	ASSERT_N_EQUAL(bundle_command_list, nullptr);
	CommandList->ExecuteBundle(bundle_command_list);
}

D3D12BundledCommandList::D3D12BundledCommandList(D3D12GraphicsLogicalDevice& Device, D3D12CommandBufferAllocator& InitialAllocator, bool ImmediateExecution, bool ProfilingMarkers, std::underlying_type_t<Earendil::Graphics::ExecutionDomain> DomainRestrictionMask) noexcept : D3D12CommandListCommon<Earendil::Graphics::IBundledCommandList>(Device, InitialAllocator,ImmediateExecution, ProfilingMarkers, DomainRestrictionMask)
{
}
