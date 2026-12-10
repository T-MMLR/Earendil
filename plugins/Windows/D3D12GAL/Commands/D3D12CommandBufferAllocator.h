#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_BUFFER_ALLOCATOR_H
#define EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_BUFFER_ALLOCATOR_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG

#include "../D3D12Queue.h" // D3D12Queue

#include <memory> // std::weak_ptr

#include <common/IncludeBeforeWindowsHeaders.h>

#include <directx/d3d12.h> // ID3D12CommandAllocator, ID3D12Device
#include <handleapi.h> // HANDLE, INVALID_HANDLE_VALUE
#include <wrl.h> // ComPtr

using Microsoft::WRL::ComPtr;

namespace Earendil::D3D12GAL
{
	/**
	 * @brief A D3D12 command allocator wrapper over a ID3D12CommandAllocator (no other interface version).
	 * 
	 * A D3D12 command allocator's backing memory can only grow, even calling Reset doesn't free the memory, just marks it as reusable.
	 * Their memory footprint is therefore equal to the maximum submitted workload memory during their lifetime.
	 * 
	 * Only one single command list can be in a "recording" state on that command allocator at a time.
	 * 
	 * You can't reset (and potentially overwrite backing memory) a command allocator while the GPU is still executing the commands, use a fence to detect if the work has finished.
	 * 
	 * 
	 * Lifetime :
	 * - Create from the ID3D12Device using CreateCommandAllocator (based on the command list type)
	 * - Record X command lists (one after another) and submit command lists
	 * - After the GPU has finished executing work (using a fence value), reset the command allocator
	 * 
	 * In a multithreaded scenario, each recorder thread has its own command allocator for the current frame, records several command lists to it
	 * 
	 * TODO : rename to D3D12CommandAllocator
	 */
	class D3D12CommandBufferAllocator final
	{
	public:
		explicit D3D12CommandBufferAllocator(ID3D12Device& Device, const D3D12Queue& Owner);

		void Reset();

		ID3D12CommandAllocator *GetD3D12CommandAllocator();

		// Command lists can only be reset with an allocator of the same type
		[[nodiscard]] ::D3D12_COMMAND_LIST_TYPE GetType() const noexcept { return Type; }

	private:
		::ComPtr<ID3D12CommandAllocator> CommandAllocator{ nullptr };
		::D3D12_COMMAND_LIST_TYPE Type{ ::D3D12_COMMAND_LIST_TYPE_NONE };
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_BUFFER_ALLOCATOR_H