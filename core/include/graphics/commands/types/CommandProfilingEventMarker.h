#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_PROFILING_EVENT_MARKER_H
#define EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_PROFILING_EVENT_MARKER_H

#include <graphics/commands/ICommand.h>

#include <span> // std::span
#include <cstddef> // std::byte
#include <cstdint> // std::uint8_t
#include <string> // std::string
#include <utility> // std::move

namespace Earendil::Graphics::Commands
{
	enum class ProfilingEventType : std::uint8_t
	{
		BEGIN_EVENT,
		END_EVENT,
		MARKER
	};

	class alignas(COMMAND_ALIGNMENT) CommandProfilingEventMarker final : public CommandPacketBase<CommandExecutionLaneType::ALL, CommandTypeName("ProfilingEventMarker")>
	{
	public:
		std::string EventName;
		ProfilingEventType Type;

	public:
		explicit inline CommandProfilingEventMarker(std::string Name, ProfilingEventType EventType) : EventName{ std::move(Name) }, Type{ EventType }
		{ }
	};

	static_assert(CommandPacket<CommandProfilingEventMarker>);
}

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_PROFILING_EVENT_MARKER_H