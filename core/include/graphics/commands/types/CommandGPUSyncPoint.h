#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_GPU_SYNC_POINT_H
#define EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_GPU_SYNC_POINT_H

#include <graphics/commands/ICommand.h>

#include <graphics/synchronization/Fence.h> // SyncPoint


namespace Earendil::Graphics::Commands
{
	;

	class alignas(COMMAND_ALIGNMENT) CommandGPUSyncPoint final : public CommandPacketBase<CommandExecutionLaneType::TRANSFER, CommandTypeName("CommandGPUSyncPoint")>
	{
	public:
		enum class SyncType
		{
			SIGNAL,
			WAIT
		};
	public:
		SyncPoint Sync;
		SyncType Type;

	public:
		constexpr CommandGPUSyncPoint(SyncPoint Sync, SyncType Type) noexcept : Sync{ Sync }, Type{ Type }
		{}
	};

	static_assert(CommandPacket<CommandGPUSyncPoint>);
}

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_GPU_SYNC_POINT_H