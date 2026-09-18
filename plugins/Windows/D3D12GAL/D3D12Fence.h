#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_D3D12_FENCE_H
#define EARENDIL_PLUGINS_D3D12_GAL_D3D12_FENCE_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG

#include <cstddef> // std::size_t
#include <string> // std::string
#include <optional> // std::optional, std::nullopt

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <directx/d3d12.h> // D3D12_COMMAND_LIST_TYPE, ID3D12Device, ID3D12Fence
#include <handleapi.h> // HANDLE, INVALID_HANDLE_VALUE
#include <wrl.h> // ComPtr

using Microsoft::WRL::ComPtr;

namespace Earendil::D3D12GAL
{
	class D3D12Queue;

	// See : https://github.com/FlaxEngine/FlaxEngine/blob/f42a9a760adee861860a73a443b8013ba660ff41/Source/Engine/GraphicsDevice/DirectX/DX12/CommandQueueDX12.h#L27
	// See this for Vulkan : https://themaister.net/blog/2019/08/14/yet-another-blog-explaining-vulkan-synchronization/
	// See this for Vulkan : https://docs.vulkan.org/spec/latest/chapters/synchronization.html
	// See synchronization presentation : https://gpuopen.com/download/gdc-2019-agtd5-breaking-down-barriers.pdf
	class D3D12Fence final
	{
		D3D12Fence(ID3D12Device& Device, std::optional<std::string> OptionalDebugName = std::nullopt);
		~D3D12Fence();

		[[nodiscard]] std::size_t GetCurrentValue() const;
		/**
		 * Queue up a GPU wait for the fence to reach (or go above) the specified value.
		 * 
		 * Doesn't block the calling thread, but enqueues a wait in the queue.
		 * The command queue will wait until Value is reached.
		 * @param CommandQueue 
		 * @param Value 
		 */
		void EnqueueWaitForValueOnGPU(D3D12Queue& CommandQueue, std::size_t Value);
		/**
		 * @brief Set the fence reached value from the CPU side.
		 * Can be used in conjunction with EnqueueWaitForValueOnGPU to wait on GPU side.
		 * @param Value 
		 */
		void SetFenceValue(std::size_t Value);

	private:
		const std::string& GetDisplayName() const;

	private:
		::ComPtr<ID3D12Fence> Fence{ nullptr };
		::HANDLE EventHandle{ INVALID_HANDLE_VALUE };
		std::size_t FenceValue{ 0 };

#if defined(EARENDIL_DEBUG)
		std::string DebugName;
#endif
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_D3D12_FENCE_H