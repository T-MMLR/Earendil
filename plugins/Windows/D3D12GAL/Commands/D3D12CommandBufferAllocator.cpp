#include "D3D12CommandBufferAllocator.h"

#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_ERROR_BREAK

#include "../D3D12GAL.h" // D3D12GAL_LOGGER

#include <utility> // std::to_underlying

using namespace Earendil::D3D12GAL;
using namespace Earendil::Graphics;

D3D12CommandBufferAllocator::D3D12CommandBufferAllocator(ID3D12Device& Device, D3D12Queue *OwnerQueue) : CommandAllocator{ nullptr }, Owner{ OwnerQueue }
{
	if (Owner)
	{
		const ::D3D12_COMMAND_LIST_TYPE queue_type{ Owner->GetQueueType() };
		if (FAILED(Device.CreateCommandAllocator(queue_type, IID_PPV_ARGS(CommandAllocator.GetAddressOf()))))
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Failed to create ID3D12CommandAllocator for queue type {}.", std::to_underlying(queue_type));
			CommandAllocator = nullptr;
			Owner = nullptr;
		}
	}
	else
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "nullptr or expired owner D3D12Queue for D3D12CommandBufferAllocator creation.");
	}
}

void D3D12CommandBufferAllocator::Reset()
{
	ASSERT_N_EQUAL(CommandAllocator, nullptr);

	// E_FAIL should be returned if there is a command list still active associated with this command allocator
	if (FAILED(CommandAllocator->Reset()))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Failed to reset ID3D12CommandAllocator, maybe a command buffer is still active.");
		return;
	}
}

ID3D12CommandAllocator *D3D12CommandBufferAllocator::GetD3D12CommandAllocator()
{
	return CommandAllocator.Get();
}
