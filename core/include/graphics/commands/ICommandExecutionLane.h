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

	

	/**
	 * @brief Created from a logical device.
	 */
	/*class OBSOLETE_ICommandExecutionLane
	{
	public:

		[[nodiscard]] virtual std::unique_ptr<ICommandList> CreateCommandList(CommandListType Type, CommandListExecutionHint Execution) = 0;
		virtual EmptyResult<std::string> Submit(IDirectCommandList& CommandList) = 0;
		virtual Result<Earendil::Graphics::SyncPoint, std::string> SubmitAndCreateSyncPoint(IDirectCommandList& CommandList) = 0;
		
		virtual std::underlying_type_t<ExecutionDomain> GetSupportedExecutionDomains() const = 0;

		virtual Result<Earendil::Graphics::SyncPoint, std::string> EmplaceNewGPUSyncPoint() = 0;
		virtual EmptyResult<std::string> EmplaceGPUSyncPoint(SyncPoint Sync) = 0;
		virtual EmptyResult<std::string> WaitGPUSyncPoint(SyncPoint Sync) = 0;
	};*/
}



#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_ICOMMAND_EXECUTION_LANE_H