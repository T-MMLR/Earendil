#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMANDS_ICOMMAND_EXECUTION_LANE_H
#define EARENDIL_CORE_GRAPHICS_COMMANDS_ICOMMAND_EXECUTION_LANE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Result.h> // Result, EmptyResult
#include <common/Bitflag.h> // BitFlag
#include <graphics/synchronization/Fence.h> // SyncPoint

#include <type_traits> // std::underlying_type_t
#include <string> // std::string
#include <memory> // std::shared_ptr

namespace Earendil::Graphics
{
	class IDirectCommandList;
	class ICommandList;

	// Maybe rename to capability/domain
	// Helps the implementation choose the actual command list supported features and queue. These are mutually exclusive
	// Unreal Engine equivalent : ERDGPassFlags
	enum class ExecutionDomain
	{
		NONE = 0,
		TRANSFER = 1 << 0,	
		COMPUTE = 1 << 1,
		GRAPHICS = 1 << 2,
		/**
		 * @brief Neural engines/AI.
		 *
		 * Vulkan : VK_ARM_data_graph
		 */
		MACHINE_LEARNING = 1 << 3,
		/**
		 * @brief On NVIDIA GPUs, since the Turing architecture, a dedicated hardware accelerator for optical flow computation has been added.
		 * NVIDIA Optical Flow Accelerator (OFA) : https://developer.nvidia.com/docs/drive/drive-os/archives/6.0.4/linux/sdk/common/topics/nvmedia_understand/OpticalFlowAccelerator.html
		 */
		OPTICAL_FLOW = 1 << 4
		// Maybe add VIDEO
	};

	/**
	 * @brief Created from a logical device.
	 */
	class ICommandExecutionLane
	{
	public:

		[[nodiscard]] virtual std::unique_ptr<ICommandList> CreateCommandList(CommandListType Type, CommandListExecutionHint Execution) = 0;
		/**
		 * @brief Only direct command lists can be submitted, they must be in CLOSED state.
		 * @param CommandList 
		 */
		virtual EmptyResult<std::string> Submit(IDirectCommandList& CommandList) = 0;
		virtual Result<Earendil::Graphics::SyncPoint, std::string> SubmitAndCreateSyncPoint(IDirectCommandList& CommandList) = 0;
		
		virtual std::underlying_type_t<ExecutionDomain> GetSupportedExecutionDomains() const = 0;

		virtual Result<Earendil::Graphics::SyncPoint, std::string> EmplaceNewGPUSyncPoint() = 0;
		virtual EmptyResult<std::string> EmplaceGPUSyncPoint(SyncPoint Sync) = 0;
		virtual EmptyResult<std::string> WaitGPUSyncPoint(SyncPoint Sync) = 0;
	};
}

// Global namespace
ENUM_BITFLAG_OPERATORS(Earendil::Graphics::ExecutionDomain)

static_assert(Earendil::BitFlag<Earendil::Graphics::ExecutionDomain>);

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_ICOMMAND_EXECUTION_LANE_H