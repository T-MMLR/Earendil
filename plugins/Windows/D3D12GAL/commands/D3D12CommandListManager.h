#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_LIST_MANAGER_H
#define EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_LIST_MANAGER_H

#include "D3D12CommandBufferAllocator.h" // D3D12CommandBufferAllocator
#include "../D3D12Queue.h" // D3D12Queue

#include <queue> // std::queue
#include <memory> // std::unique_ptr
#include <functional> // std::function

#include <common/IncludeBeforeWindowsHeaders.h>

#include <directx/d3d12.h> // ID3D12Device
#include <wrl.h> // ComPtr

using Microsoft::WRL::ComPtr;

namespace Earendil::D3D12GAL
{
	class D3D12CommandListManager
	{
	public:
		template<typename T>
		using PooledPointer = std::unique_ptr<T, std::function<void(T*)>>;

		[[nodiscard]] PooledPointer<D3D12CommandBufferAllocator> AcquireAllocator(const D3D12Queue& Queue);

	private:
		void ReleaseAllocator(D3D12CommandBufferAllocator *Allocator);

	private:
		std::queue<std::unique_ptr<D3D12CommandBufferAllocator>> AllocatorPool{};
		::ComPtr<ID3D12Device> D3D12Device{ nullptr };
	};

}

#endif // EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_LIST_MANAGER_H