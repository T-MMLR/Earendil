#include "D3D12Queue.h"

#include <common/Asserts.h> // ASSERT, ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_ERROR_BREAK
#include <common/Utils_Windows.h> // GetLastErrorCodeString
#include "D3D12GraphicsLogicalDevice.h" // D3D12GraphicsLogicalDevice
#include "D3D12GAL.h" // D3D12GAL_LOGGER

Earendil::D3D12GAL::D3D12Queue::D3D12Queue(Earendil::D3D12GAL::D3D12QueueType Type, Earendil::D3D12GAL::D3D12GraphicsLogicalDevice& Device, [[maybe_unused]] std::optional<std::string> DebugName/* = std::nullopt*/, bool AllowGPUTimeout/* = true*/) : QueueType{Type}, Device{Device}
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

Earendil::D3D12GAL::D3D12QueueType Earendil::D3D12GAL::D3D12Queue::GetQueueType() const
{
	return QueueType;
}

Microsoft::WRL::ComPtr<ID3D12CommandQueue> Earendil::D3D12GAL::D3D12Queue::GetD3D12CommandQueue() const
{
	return Queue;
}

constexpr bool Earendil::D3D12GAL::D3D12Queue::IsSupportedCommandListType(D3D12_COMMAND_LIST_TYPE CommandListType)
{
	switch (CommandListType)
	{
	case D3D12_COMMAND_LIST_TYPE_DIRECT:
	case D3D12_COMMAND_LIST_TYPE_COMPUTE:
	case D3D12_COMMAND_LIST_TYPE_COPY:
		return true;
	default:
		return false;
	}
}

constexpr D3D12_COMMAND_LIST_TYPE Earendil::D3D12GAL::D3D12Queue::EarendilToD3D12CommandListType(Earendil::D3D12GAL::D3D12QueueType Type)
{
	switch (Type)
	{
	case Earendil::D3D12GAL::D3D12QueueType::DIRECT:
		return D3D12_COMMAND_LIST_TYPE_DIRECT;
	case Earendil::D3D12GAL::D3D12QueueType::COMPUTE:
		return D3D12_COMMAND_LIST_TYPE_COMPUTE;
	case Earendil::D3D12GAL::D3D12QueueType::COPY:
		return D3D12_COMMAND_LIST_TYPE_COPY;
	default:
		// Unknown enum value
		UNREACHEABLE();
		return D3D12_COMMAND_LIST_TYPE_NONE;
	}
}

constexpr std::string_view Earendil::D3D12GAL::D3D12Queue::GetCommandListTypeString(D3D12QueueType Type)
{
	using namespace std::string_view_literals;

	switch (Type)
	{
	case Earendil::D3D12GAL::D3D12QueueType::DIRECT:
		return "Direct (Graphics)"sv;
	case Earendil::D3D12GAL::D3D12QueueType::COMPUTE:
		return "Compute"sv;
	case Earendil::D3D12GAL::D3D12QueueType::COPY:
		return "Copy"sv;
	default:
		// Unknown enum value
		UNREACHEABLE();
		return "None";
	}
}
