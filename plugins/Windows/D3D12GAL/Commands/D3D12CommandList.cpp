#include "D3D12CommandList.h"

#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_ERROR, LOG_ERROR_BREAK
#include <common/Utils_Windows.h> // GetLastErrorCodeString

#include <graphics/commands/types/CommandInsertDebugMarker.h> // CommandInsertDebugMarker


using namespace Earendil::D3D12GAL;
using namespace Earendil::Graphics;
using namespace Earendil::Graphics::Commands;

D3D12CommandListCommon::D3D12CommandListCommon(ID3D12Device& Device, D3D12CommandBufferAllocator& InitialAllocator, ::D3D12_COMMAND_LIST_TYPE D3D12Type, CommandListType Type) noexcept : OwnerDevice{ &Device }, CurrentCommandBufferAllocator{ &InitialAllocator }, D3D12Type{ D3D12Type }, Type { Type }
{
	ASSERT_N_EQUAL(D3D12Type, ::D3D12_COMMAND_LIST_TYPE_NONE);

	// CreateCommandList creates a command list from an ID3D12CommandAllocator, in an initial recording state (it needs a ID3D12CommandAllocator and optionally an initial PSO.
	// CreateCommandList1 creates a command list in a closed state, very minimal overhead. You then manually call Reset (passing in the ID3D12CommandAllocator).
	// We should favor that second approach that sets the command list in a lighter state, only passing the command allocator when starting recording.

	// If the translation is clunky, error-prone, switch to a registry based system, like resources with callbacks for support querying, translation, etc...

	::ComPtr<ID3D12Device4> device_4{ nullptr };
	if (SUCCEEDED(Device.QueryInterface(IID_PPV_ARGS(device_4.GetAddressOf()))))
	{
		// No flags are available
		if (FAILED(device_4->CreateCommandList1(0u, D3D12Type, ::D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(CommandList.GetAddressOf()))))
		{
			// Log error and continue
			LOG_ERROR(D3D12_COMMAND_LOGGER, "Could not create closed command list using ID3D12Device4 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
	}

	// If ID3D12Device4 is not available or CreateCommandList1 didn't succeed, fallback to ID3D12Device::CreateCommandList
	if (!CommandList)
	{
		ASSERT_N_EQUAL(CurrentCommandBufferAllocator, nullptr);
		// The initial PSO is optional. If nullptr, the D3D12 runtime will create a dummy PSO, which shouldn't be a noticeable overhead for direct command lists.
		// For bundle command lists, we should try to pass a small, reusable PSO, because the cost of creating that default one will be higher (relatively, given that bundle command lists are generally smaller)
		if (FAILED(Device.CreateCommandList(0u, D3D12Type, GetD3D12CommandAllocator(), /* initial PSO */ nullptr, IID_PPV_ARGS(CommandList.GetAddressOf()))))
		{
			LOG_ERROR_BREAK(D3D12_COMMAND_LOGGER, "Could not create command list using ID3D12Device : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
		else
		{
			// The CommandList starts in an initial recording state, close it to match the library requirements and the ID3D12Device4::CreateCommandList1 logic
			if (FAILED(CommandList->Close()))
			{
				LOG_ERROR_BREAK(D3D12_COMMAND_LOGGER, "Could not close command list to set correct initial state : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			}
		}
	}
}

bool D3D12CommandListCommon::CommonSupportsCommandType(const CommandID& ID, CommandListType Type) const
{
	// No need to check for execution domain restrictions as it was already checked in the caller method (parameterless ICommandList::SupportCommandType)
	switch (ID)
	{
	case CommandInsertDebugMarker::TypeID:
		return true;
	default:
		return false;
	}
	return false;
}

void D3D12CommandListCommon::CommonOnBegin()
{
	ASSERT_N_EQUAL(CommandList, nullptr);
	ASSERT_N_EQUAL(CurrentCommandBufferAllocator, nullptr);

	// Reset works on both direct and bundle command lists
	// The list must be in closed state

	// nullptr PSO will cause the D3D12 runtime to create a default PSO
	if (FAILED(CommandList->Reset(CurrentCommandBufferAllocator->GetD3D12CommandAllocator(), nullptr)))
	{
		LOG_ERROR_BREAK(D3D12_COMMAND_LOGGER, "Could not reset command list to recording state : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}
}

void D3D12CommandListCommon::CommonOnClose()
{
	ASSERT_N_EQUAL(CommandList, nullptr);

	if (FAILED(CommandList->Close()))
	{
		LOG_ERROR_BREAK(D3D12_COMMAND_LOGGER, "Could not close command list : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}
}

void D3D12CommandListCommon::ExecuteCommandPacketImpl(const Earendil::Graphics::CommandID& ID, const void *PacketData)
{
	ASSERT_N_EQUAL(PacketData, nullptr);
	// A switch statement is compiled down to a jump table, making the execution very fast and avoiding the slowness of virtual functions
	switch (ID)
	{
	case CommandInsertDebugMarker::TypeID:
	{
		const CommandInsertDebugMarker *insert_debug_marker{ reinterpret_cast<const CommandInsertDebugMarker *>(PacketData) };
		CommandList->SetMarker(0u, insert_debug_marker->NonOwningData.data(), static_cast<::UINT>(insert_debug_marker->NonOwningData.size()));
		break;
	}
	default:
		LOG_ERROR_BREAK(D3D12_COMMAND_LOGGER, "Can not execute command of type {}, this should be caught by CommonSupportsCommandType.", ID);
		return;
	}
}

ID3D12GraphicsCommandList *D3D12CommandListCommon::GetD3D12CommandList()
{
	return CommandList.Get();
}

ID3D12CommandAllocator *D3D12CommandListCommon::GetD3D12CommandAllocator()
{
	if (!CurrentCommandBufferAllocator)
	{
		return nullptr;
	}
	ASSERT_N_EQUAL(CurrentCommandBufferAllocator->GetD3D12CommandAllocator(), nullptr);
	return CurrentCommandBufferAllocator->GetD3D12CommandAllocator();
}

void D3D12CommandListCommon::CreateD3D12CommandList()
{
	ASSERT_N_EQUAL(OwnerDevice, nullptr);

	::ComPtr<ID3D12Device4> device_4{ nullptr };
	if (SUCCEEDED(OwnerDevice->QueryInterface(IID_PPV_ARGS(device_4.GetAddressOf()))))
	{
		// No flags are available
		if (FAILED(device_4->CreateCommandList1(0u, D3D12Type, ::D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(CommandList.GetAddressOf()))))
		{
			// Log error and continue
			LOG_ERROR(D3D12_COMMAND_LOGGER, "Could not create closed command list using ID3D12Device4 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
	}

	// If ID3D12Device4 is not available or CreateCommandList1 didn't succeed, fallback to ID3D12Device::CreateCommandList
	if (!CommandList)
	{
		ASSERT_N_EQUAL(CurrentCommandBufferAllocator, nullptr);
		// The initial PSO is optional. If nullptr, the D3D12 runtime will create a dummy PSO, which shouldn't be a noticeable overhead for direct command lists.
		// For bundle command lists, we should try to pass a small, reusable PSO, because the cost of creating that default one will be higher (relatively, given that bundle command lists are generally smaller)
		if (FAILED(OwnerDevice->CreateCommandList(0u, D3D12Type, GetD3D12CommandAllocator(), /* initial PSO */ nullptr, IID_PPV_ARGS(CommandList.GetAddressOf()))))
		{
			LOG_ERROR_BREAK(D3D12_COMMAND_LOGGER, "Could not create command list using ID3D12Device : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
		else
		{
			// The CommandList starts in an initial recording state, close it to match the library requirements and the ID3D12Device4::CreateCommandList1 logic
			if (FAILED(CommandList->Close()))
			{
				LOG_ERROR_BREAK(D3D12_COMMAND_LOGGER, "Could not close command list to set correct initial state : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			}
		}
	}
}

D3D12DirectCommandList::D3D12DirectCommandList(ID3D12Device& Device, D3D12CommandBufferAllocator& InitialAllocator, ::D3D12_COMMAND_LIST_TYPE D3D12Type, bool ImmediateExecution, bool ProfilingMarkers, std::underlying_type_t<Earendil::Graphics::ExecutionDomain> DomainRestrictionMask) noexcept : IDirectCommandList(ImmediateExecution, ProfilingMarkers, DomainRestrictionMask), D3D12CommandListCommon(Device, InitialAllocator, D3D12Type, CommandListType::DIRECT)
{
}

bool D3D12DirectCommandList::SupportsCommandTypeImpl(const CommandID& ID) const
{
	return CommonSupportsCommandType(ID, GetCommandListType());
}

void D3D12DirectCommandList::ExecuteCommandPacketImpl(const CommandID& ID, std::span<const std::byte> PacketData)
{
	ASSERT(PacketData.size() > 0);
}

void D3D12DirectCommandList::BeginImpl()
{
	CommonOnBegin();
}

void D3D12DirectCommandList::CloseImpl()
{
	CommonOnClose();
}

void D3D12DirectCommandList::ExecuteBundledCommandList(IBundledCommandList *TargetCommandList)
{
	ASSERT_N_EQUAL(TargetCommandList, nullptr);
}

D3D12BundledCommandList::D3D12BundledCommandList(ID3D12Device& Device, D3D12CommandBufferAllocator& InitialAllocator, bool ImmediateExecution, bool ProfilingMarkers, std::underlying_type_t<Earendil::Graphics::ExecutionDomain> DomainRestrictionMask) noexcept : IBundledCommandList(ImmediateExecution, ProfilingMarkers, DomainRestrictionMask), D3D12CommandListCommon(Device, InitialAllocator, ::D3D12_COMMAND_LIST_TYPE_BUNDLE, CommandListType::BUNDLE)
{
}

bool D3D12BundledCommandList::SupportsCommandTypeImpl(const CommandID& ID) const
{
	return CommonSupportsCommandType(ID, GetCommandListType());
}

void D3D12BundledCommandList::ExecuteCommandPacketImpl(const CommandID& ID, std::span<const std::byte> PacketData)
{
	ASSERT(PacketData.size() > 0);
}

void D3D12BundledCommandList::BeginImpl()
{
	CommonOnBegin();
}

void D3D12BundledCommandList::CloseImpl()
{
	CommonOnClose();
}
