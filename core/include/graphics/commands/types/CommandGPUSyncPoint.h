#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_GPU_SYNC_POINT_H
#define EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_GPU_SYNC_POINT_H

#include <graphics/commands/ICommand.h>

#include <graphics/synchronization/Fence.h> // SyncPoint


namespace Earendil::Graphics::Commands
{
	/**
	 * @brief D3D12 Enhanced Barriers : "Fence Barriers" feature. Still very experimental. Allows the GPU to signal/wait on a fence, within a command list, in-between commands.
	 * Test for Fence Barriers (Tier 1) support (Agility SDK 1.719 preview).
	 * 
	 * For now, Tier 1 only allows WaitBarrier to wait for fences that have to be signal in the same command list execution context (SubmitCommandLists call).
	 * In the future, Tier 2, should allow WaitBarrier to wait for any fence (signaled by CPU or other GPU queues or other GPU command lists).
	 */
	class alignas(COMMAND_ALIGNMENT) CommandGPUSyncPoint final : public CommandPacketBase<ExecutionDomain::NONE, CommandTypeName("CommandGPUSyncPoint")>
	{
	public:
		enum class SyncType
		{
			/**
			 * @brief D3D12 SignalBarrier
			 */
			SIGNAL,
			/**
			 * @brief D3D12 WaitBarrier
			 */
			WAIT
		};
	public:
		SyncPoint Sync;
		SyncType Type;

	public:
		CommandGPUSyncPoint(SyncPoint Sync, SyncType Type) noexcept : Sync{ Sync }, Type{ Type }
		{}
	};

	static_assert(CommandPacket<CommandGPUSyncPoint>);
}

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_GPU_SYNC_POINT_H