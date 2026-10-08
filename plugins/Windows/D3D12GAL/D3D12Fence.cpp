#include "D3D12Fence.h"

#include <common/Asserts.h> // ASSERT_EQUAL, ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_ERROR_BREAK
#include <common/Utils_Windows.h> // GetLastErrorCodeString

#include "D3D12GAL.h" // D3D12GAL
#include "D3D12Queue.h" // D3D12Queue

using namespace Earendil::D3D12GAL;

D3D12Fence::D3D12Fence(ID3D12Device& Device, std::optional<std::string> OptionalDebugName/* = std::nullopt*/)
{
	ASSERT_EQUAL(Fence, nullptr);

	if (FAILED(Device.CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(Fence.GetAddressOf()))))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not create D3D12 fence '{}' : '{}'.", OptionalDebugName.value_or("<unknown fence>"), Earendil::Windows::GetLastErrorCodeString());
		return;
	}

#if defined(EARENDIL_DEBUG)
	if (OptionalDebugName.has_value())
	{
		std::wstring wide_string{ OptionalDebugName.value().begin(), OptionalDebugName.value().end() };
		if (FAILED(Fence->SetName(wide_string.c_str())))
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not set debug name ('{}') of D3D12 fence : '{}'.", OptionalDebugName.value(), Earendil::Windows::GetLastErrorCodeString());
			return;
		}
		DebugName = OptionalDebugName.value();
	}
#endif

	EventHandle = CreateEvent(nullptr, FALSE, FALSE, nullptr);
	ASSERT_N_EQUAL(EventHandle, nullptr);
}

D3D12Fence::~D3D12Fence()
{
	ASSERT_N_EQUAL(Fence, nullptr);
	ASSERT_N_EQUAL(EventHandle, INVALID_HANDLE_VALUE);

	if (!::CloseHandle(EventHandle))
	{
		// TODO : log error
	}
	EventHandle = INVALID_HANDLE_VALUE;

	Fence->Release();
	Fence = nullptr;
}

std::size_t Earendil::D3D12GAL::D3D12Fence::GetCurrentValue() const
{
	ASSERT_N_EQUAL(Fence, nullptr);

#if defined(EARENDIL_DEBUG)
	const ::UINT64 d3d12_fence_value{ Fence->GetCompletedValue() };
	// See : https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12fence-getcompletedvalue#return-value
	if (d3d12_fence_value == UINT64_MAX)
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Fence {} has max value, which means that the device was removed.", GetDisplayName());
		return static_cast<std::size_t>(UINT64_MAX);
	}
	ASSERT_EQUAL(d3d12_fence_value, FenceValue);
#endif

	return FenceValue;
}

void D3D12Fence::EnqueueWaitForValueOnGPU(D3D12Queue& CommandQueue, std::size_t Value)
{
	ASSERT_N_EQUAL(Fence, nullptr);
	// TODO : maybe do nothing if Value <= CurrentValue
	if (FAILED(CommandQueue.GetD3D12CommandQueue()->Wait(Fence.Get(), Value)))
	{
		// TODO : log error
	}
}

void D3D12Fence::SetFenceValue(std::size_t Value)
{
	ASSERT_N_EQUAL(Fence, nullptr);

	if (Value < FenceValue)
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Tried to set fence {} value to {} which is lower than current value {}.", GetDisplayName(), Value, FenceValue);
	}
}

const std::string& D3D12Fence::GetDisplayName() const
{
#if defined(EARENDIL_DEBUG)
	return DebugName;
#else
	static std::string NAME{ "D3D12Fence" };
	return NAME;
#endif
}

/*

#ifdef PIX_ENABLED
	PIXNotifyWakeFromFenceSignal(fence->event_handle);
#endif

*/
