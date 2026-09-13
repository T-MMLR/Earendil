#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_INSERT_DEBUG_MARKER_H
#define EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_INSERT_DEBUG_MARKER_H

#include <graphics/commands/ICommand.h>

#include <span> // std::span
#include <cstddef> // std::byte

namespace Earendil::Graphics::Commands
{
	// This is just a test command packet that should call ID3D12GraphicsCommandList::SetMarker, as it is the simplest command available
	class alignas(COMMAND_ALIGNMENT) CommandInsertDebugMarker final : public CommandPacketBase<CommandExecutionLaneType::GRAPHICS, CommandTypeName("InsertDebugMarker")>
	{
	public:
		// This must outlive the command translation
		std::span<const std::byte> NonOwningData;
	};

	static_assert(CommandPacket<CommandInsertDebugMarker>);
}

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_INSERT_DEBUG_MARKER_H