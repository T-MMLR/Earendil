#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_QUEUE_H
#define EARENDIL_PLUGINS_D3D12_GAL_QUEUE_H

#include <common/Asserts.h> // ASSERT, ASSERT_N_EQUAL, UNREACHEABLE

#include <graphics/commands/CommandExecutionLane.h> // CommandExecutionLaneType

#include <cstdint> // std::uint8_t
#include <optional> // std::optional, std::nullopt
#include <string> // std::string
#include <string_view> // std::string_view

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <directx/d3d12.h> // D3D12_COMMAND_LIST_TYPE, ID3D12Queue
#include <wrl.h> // ComPtr


namespace Earendil::D3D12GAL
{
	class D3D12GraphicsLogicalDevice;


	/**
	 * @brief A utility wrapper class to simplify the use of D3D12 command queues.
	 * See : https://learn.microsoft.com/en-us/windows/win32/direct3d12/design-philosophy-of-command-queues-and-command-lists
	 */
	class D3D12Queue final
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

		/**
		 * @brief Utility function to convert between an Earendil D3D12QueueType to the corresponding D3D D3D12_COMMAND_LIST_TYPE
		 * enum value for creating a queue.
		 * @param Type The Earendil queue type.
		 * @return The corresponding D3D enum value.
		 */
		[[nodiscard]] static constexpr D3D12_COMMAND_LIST_TYPE EarendilToD3D12CommandListType(Earendil::Graphics::CommandExecutionLaneType Type)
		{
			using Earendil::Graphics::CommandExecutionLaneType;
			switch (Type)
			{
			case CommandExecutionLaneType::GRAPHICS:
				return D3D12_COMMAND_LIST_TYPE_DIRECT;
			case CommandExecutionLaneType::COMPUTE:
				return D3D12_COMMAND_LIST_TYPE_COMPUTE;
			case CommandExecutionLaneType::TRANSFER:
				return D3D12_COMMAND_LIST_TYPE_COPY;
			default:
				// Unknown enum value
				UNREACHEABLE();
				return D3D12_COMMAND_LIST_TYPE_NONE;
			}
		}

		[[nodiscard]] static constexpr std::string_view GetCommandListTypeString(Earendil::Graphics::CommandExecutionLaneType Type)
		{
			using namespace std::string_view_literals;
			using Earendil::Graphics::CommandExecutionLaneType;

			switch (Type)
			{
			case CommandExecutionLaneType::GRAPHICS:
				return "Direct (Graphics)"sv;
			case CommandExecutionLaneType::COMPUTE:
				return "Compute"sv;
			case CommandExecutionLaneType::TRANSFER:
				return "Copy"sv;
			default:
				// Unknown enum value
				UNREACHEABLE();
				return "None"sv;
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