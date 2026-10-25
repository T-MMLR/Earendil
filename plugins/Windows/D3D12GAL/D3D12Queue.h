#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_QUEUE_H
#define EARENDIL_PLUGINS_D3D12_GAL_QUEUE_H

#include <common/Asserts.h> // ASSERT, ASSERT_N_EQUAL, UNREACHEABLE

#include <graphics/commands/ICommandExecutionLane.h>
#include <graphics/commands/CommandCommon.h> // CommandListExecutionHint
#include <graphics/commands/ICommandList.h> // ICommandList, CommandListType, IDirectCommandList

#include <cstdint> // std::uint8_t
#include <optional> // std::optional, std::nullopt
#include <string> // std::string
#include <string_view> // std::string_view

#include <common/IncludeBeforeWindowsHeaders.h>

#include <directx/d3d12.h> // D3D12_COMMAND_LIST_TYPE, ID3D12Queue
#include <wrl.h> // ComPtr


namespace Earendil::D3D12GAL
{
	class D3D12GraphicsLogicalDevice;


	/**
	 * @brief A utility wrapper class to simplify the use of D3D12 command queues.
	 * See : https://learn.microsoft.com/en-us/windows/win32/direct3d12/design-philosophy-of-command-queues-and-command-lists
	 */
	class D3D12Queue final : public Earendil::Graphics::ICommandExecutionLane
	{
	public:
		/**
		 * @brief Creates a D3D12 command queue on the D3D12 device. 
		 * @param Type The type of queue to create.
		 * @param Device The underlying D3D12 device.
		 * @param DebugName An optional debug name given to the queue. Will be ignored in non EARENDIL_DEBUG builds.
		 * @param AllowGPUTimeout Whether to allow GPU timeout detection for this queue (default : true). If false, the queue might hang indefinitely during DMA transfers.
		 * With D3D12_COMMAND_QUEUE_FLAG_DISABLE_GPU_TIMEOUT, DMA transfers timeout (> 2s) will not remove the device. The OS won't trigger a TDR.
		 * 
		 * It won't affect graphics or compute workloads TDR.
		 */
		explicit D3D12Queue(Earendil::Graphics::CommandExecutionLaneType Type, D3D12GraphicsLogicalDevice& Device, std::optional<std::string> DebugName = std::nullopt, bool AllowGPUTimeout = true);

		// Inherited via ICommandExecutionLane
		std::unique_ptr<Earendil::Graphics::ICommandList> CreateCommandList(Earendil::Graphics::CommandListType Type, Earendil::Graphics::CommandListExecutionHint Execution) override;
		EmptyResult<std::string> Submit(Earendil::Graphics::IDirectCommandList& CommandList) override;
		Result<Earendil::Graphics::SyncPoint, std::string> SubmitAndCreateSyncPoint(Earendil::Graphics::IDirectCommandList& CommandList) override;
		std::underlying_type_t<Earendil::Graphics::ExecutionDomain> GetSupportedExecutionDomains() const override;
		Result<Earendil::Graphics::SyncPoint, std::string> EmplaceNewGPUSyncPoint() override;
		EmptyResult<std::string> EmplaceGPUSyncPoint(Earendil::Graphics::SyncPoint Sync) override;
		EmptyResult<std::string> WaitGPUSyncPoint(Earendil::Graphics::SyncPoint Sync) override;

		[[nodiscard]] Earendil::Graphics::CommandExecutionLaneType GetQueueType() const;

		[[nodiscard]] const Microsoft::WRL::ComPtr<ID3D12CommandQueue>& GetD3D12CommandQueue() const;

		// Add a WaitBlockingForComplete()

		/**
		 * @brief Utility function to test if a command list type is supported for creating a command queue.
		 * See Microsoft documentation on ID3D12Device::CreateCommandQueue and ID3D12Device9::CreateCommandQueue1.
		 * Supported command list types :
		 * - Direct (Graphics)
		 * - Compute
		 * - Copy
		 * @param CommandListType A command list type for command queue creation.
		 * @return true if a command queue can be created with that command list type, false otherwise.
		 */
		[[nodiscard]] static constexpr bool IsSupportedCommandListType(D3D12_COMMAND_LIST_TYPE CommandListType)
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
	
	private:
		/**
		 * @brief The underlying D3D12 command queue.
		 */
		Microsoft::WRL::ComPtr<ID3D12CommandQueue> Queue{ nullptr };
		/**
		 * @brief Cached command queue type. See GetQueueType.
		 */
		Earendil::Graphics::CommandExecutionLaneType QueueType;
		D3D12GraphicsLogicalDevice& Device;


		static constexpr inline ::UINT NODE_MASK_DEFAULT{ 0 };
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_QUEUE_H