#include "D3D12Queue.h"

#include <common/Logger.h> // LOG_ERROR_BREAK
#include <common/Utils_Windows.h> // GetLastErrorCodeString
#include "D3D12GraphicsLogicalDevice.h" // D3D12GraphicsLogicalDevice
#include "D3D12GAL.h" // D3D12GAL_LOGGER

Earendil::D3D12GAL::D3D12Queue::D3D12Queue(Earendil::Graphics::CommandExecutionLaneType Type, Earendil::D3D12GAL::D3D12GraphicsLogicalDevice& Device, [[maybe_unused]] std::optional<std::string> DebugName/* = std::nullopt*/, bool AllowGPUTimeout/* = true*/) : QueueType{Type}, Device{Device}
{
	ASSERT_N_EQUAL(Device.GetD3D12Device(), nullptr);

	D3D12_COMMAND_QUEUE_DESC desc
	{
		.Type = EarendilToD3D12CommandListType(Type),
		.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL,
		// With D3D12_COMMAND_QUEUE_FLAG_DISABLE_GPU_TIMEOUT, DMA transfers timeout (> 2s) will not remove the device. The OS won't trigger a TDR.
		.Flags = AllowGPUTimeout ? D3D12_COMMAND_QUEUE_FLAG_NONE : D3D12_COMMAND_QUEUE_FLAG_DISABLE_GPU_TIMEOUT,
		.NodeMask = NODE_MASK_DEFAULT
	};

	if (FAILED(Device.GetD3D12Device()->CreateCommandQueue(&desc, IID_PPV_ARGS(Queue.GetAddressOf()))))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not create D3D12 command queue for {} : '{}'.", GetCommandListTypeString(Type), Earendil::Windows::GetLastErrorCodeString());
		return;
	}

#if defined(EARENDIL_DEBUG)
	if (DebugName.has_value())
	{
		std::wstring wide_string{ DebugName.value().begin(), DebugName.value().end() };
		if (FAILED(Queue->SetName(wide_string.c_str())))
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not set debug name ('{}') of D3D12 command queue for {} : '{}'.", DebugName.value(), GetCommandListTypeString(Type), Earendil::Windows::GetLastErrorCodeString());
			return;
		}
	}
#endif
}

Earendil::Graphics::CommandExecutionLaneType Earendil::D3D12GAL::D3D12Queue::GetQueueType() const
{
	return QueueType;
}

const Microsoft::WRL::ComPtr<ID3D12CommandQueue>& Earendil::D3D12GAL::D3D12Queue::GetD3D12CommandQueue() const
{
	return Queue;
}

std::unique_ptr<ICommandList> Earendil::D3D12GAL::D3D12Queue::CreateCommandList(CommandListType Type, CommandListExecutionHint Execution, ICommandEncoder &InitialEncoder)
{
	return std::unique_ptr<ICommandList>();
}

EmptyResult<std::string> Earendil::D3D12GAL::D3D12Queue::Submit(IDirectCommandList &CommandList)
{
	return EmptyResult<std::string>();
}

Result<Earendil::Graphics::SyncPoint, std::string> Earendil::D3D12GAL::D3D12Queue::SubmitAndCreateSyncPoint(IDirectCommandList &CommandList)
{
	return Result<Earendil::Graphics::SyncPoint, std::string>();
}

std::underlying_type_t<ExecutionDomain> Earendil::D3D12GAL::D3D12Queue::GetSupportedExecutionDomains() const
{
	return std::underlying_type_t<ExecutionDomain>();
}

Result<Earendil::Graphics::SyncPoint, std::string> Earendil::D3D12GAL::D3D12Queue::EmplaceNewGPUSyncPoint()
{
	return Result<Earendil::Graphics::SyncPoint, std::string>();
}

EmptyResult<std::string> Earendil::D3D12GAL::D3D12Queue::EmplaceGPUSyncPoint(SyncPoint Sync)
{
	return EmptyResult<std::string>();
}

EmptyResult<std::string> Earendil::D3D12GAL::D3D12Queue::WaitGPUSyncPoint(SyncPoint Sync)
{
	return EmptyResult<std::string>();
}
