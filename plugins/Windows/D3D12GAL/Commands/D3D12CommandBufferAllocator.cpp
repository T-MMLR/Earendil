#include "D3D12CommandBufferAllocator.h"

#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_ERROR_BREAK

#include "../D3D12GAL.h" // D3D12GAL_LOGGER

using namespace Earendil::D3D12GAL;
using namespace Earendil::Graphics;

D3D12CommandBufferAllocator::D3D12CommandBufferAllocator(ID3D12Device& Device, D3D12Queue *OwnerQueue) : CommandAllocator{ nullptr }, Owner{ OwnerQueue }
{
	if (Owner)
	{
		const CommandExecutionLaneType queue_type{ Owner->GetQueueType() };
		const D3D12_COMMAND_LIST_TYPE command_list_type{ D3D12Queue::EarendilToD3D12CommandListType(queue_type) };
		if (FAILED(Device.CreateCommandAllocator(command_list_type, IID_PPV_ARGS(CommandAllocator.GetAddressOf()))))
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Failed to create ID3D12CommandAllocator for queue type {}.", D3D12Queue::GetCommandListTypeString(queue_type));
			CommandAllocator = nullptr;
			Owner = nullptr;
		}
	}
	else
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "nullptr or expired owner D3D12Queue for D3D12CommandBufferAllocator creation.");
	}
}

void D3D12CommandBufferAllocator::Reset(bool FreeAllMemoryToSystem)
{
	ASSERT_N_EQUAL(CommandAllocator, nullptr);

	if (FreeAllMemoryToSystem)
	{
		LOG_DEBUG(::D3D12GAL::D3D12GAL_LOGGER, "FreeAllMemoryToSystem is not supported for D3D12CommandBufferAllocator, as D3D12 doesn't have an equivalent of vkResetCommandPool with VK_COMMAND_POOL_RESET_RELEASE_RESOURCES_BIT.");
	}

	// E_FAIL should be returned if there is a command list still active associated with this command allocator
	if (FAILED(CommandAllocator->Reset()))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Failed to reset ID3D12CommandAllocator, maybe a command buffer is still active.");
		return;
	}
}

void D3D12CommandBufferAllocator::FreeUnusedMemoryToSystem()
{
	ASSERT_N_EQUAL(CommandAllocator, nullptr);

	// Do nothing, as D3D12 doesn't have an equivalent of vkTrimCommandPool
}

ID3D12CommandAllocator *D3D12CommandBufferAllocator::GetD3D12CommandAllocator()
{
	return CommandAllocator.Get();
}
