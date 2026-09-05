#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_LIST_H
#define EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_LIST_H

#include <common/IncludeBeforeWindowsHeaders.h>
#include <graphics/commands/ICommandList.h>
#include <graphics/CommandBufferAllocator.h> // ICommandBufferAllocator

#include <directx/d3d12.h> // ID3D12CommandAllocator

#include <wrl.h> // ComPtr

using Microsoft::WRL::ComPtr;

namespace Earendil::D3D12GAL
{
	class D3D12CommandList final : public Earendil::Graphics::IDirectCommandList
	{
	public:
		explicit D3D12CommandList(bool ImmediateExecution, Earendil::Graphics::CommandListType Type, ::ComPtr<ID3D12CommandAllocator> Allocator) noexcept;

	private:
		::ComPtr<ID3D12CommandAllocator> CommandAllocator{ nullptr };
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_LIST_H