#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_BUFFER_ALLOCATOR_H
#define EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_BUFFER_ALLOCATOR_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG

#include <graphics/CommandBufferAllocator.h>
#include "../D3D12Queue.h" // D3D12Queue

#include <memory> // std::weak_ptr

#include <directx/d3d12.h> // ID3D12CommandAllocator, ID3D12Device
#include <handleapi.h> // HANDLE, INVALID_HANDLE_VALUE
#include <wrl.h> // ComPtr

using Microsoft::WRL::ComPtr;

namespace Earendil::D3D12GAL
{
	class D3D12CommandBufferAllocator final : public Earendil::Graphics::CommandBufferAllocator
	{
	public:
		explicit D3D12CommandBufferAllocator(ID3D12Device& Device, std::weak_ptr<D3D12Queue> Owner);

		// Inherited via CommandBufferAllocator
		void Reset(bool FreeAllMemoryToSystem) override;
		/**
		 * @brief Frees unused memory back to the system. Does nothing for D3D12.
		 */
		void FreeUnusedMemoryToSystem() override;

	private:
		::ComPtr<ID3D12CommandAllocator> CommandAllocator{ nullptr };
		std::weak_ptr<D3D12Queue> Owner{};
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_BUFFER_ALLOCATOR_H