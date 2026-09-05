#include "D3D12CommandList.h"

using namespace Earendil::D3D12GAL;
using namespace Earendil::Graphics;

D3D12CommandList::D3D12CommandList(bool ImmediateExecution, CommandListType Type, ::ComPtr<ID3D12CommandAllocator> Allocator) noexcept : IDirectCommandList(ImmediateExecution), CommandAllocator{ Allocator }
{
	// CreateCommandList creates a command list from an ID3D12CommandAllocator, in open state
	// CreateCommandList1 creates a command list in a closed stated, very minimal overhead. You then manually call Reset (passing in the ID3D12CommandAllocator).

	// TODO : since a single ID3D12CommandAllocator can be used to create multiple command lists but only one of them can be recording at a time, there will usually
	// be one ID3D12CommandAllocator per command list.
	// Don't expose the notion of command allocator to the main library API, have the ID3D12CommandAllocator be created and managed in this class.
	// If the translation is clunky, error-prone, switch to a registry based system, like resources with callbacks for support querying, translation, etc...
}
