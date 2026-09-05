#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMAND_COMMAND_H
#define EARENDIL_CORE_GRAPHICS_COMMAND_COMMAND_H

#include <common/Hash.h>
#include <graphics/commands/CommandExecutionLane.h> // CommandExecutionLaneType

#include <concepts> // std::same_as
#include <type_traits> // std::is_trivially_destructible_v, std::alignment_of_v
#include <cstdint> // std::uint32_t, std::size_t, std::max_align_t


namespace Earendil::Graphics
{
	// Opcode
	using CommandID = std::uint32_t;

	// Usually 8 bytes
	constexpr std::size_t COMMAND_ALIGNMENT{ std::alignment_of_v<std::max_align_t>};

	template<typename T>
	concept CommandPacket = requires
	{
		{ T::QueueCompatibility } -> std::same_as<CommandExecutionLaneType>;
		{ T::CommandName } -> std::same_as<const char *>;
		{ T::TypeID } -> std::same_as<CommandID>;
		requires std::is_trivially_destructible_v<T>;
		requires std::alignment_of_v<T> == COMMAND_ALIGNMENT;
	};

	template<CommandExecutionLaneType Lane, const char* Name>
	class alignas(COMMAND_ALIGNMENT) CommandPacketBase
	{
	public:
		static constexpr CommandExecutionLaneType QueueCompatibility{ Lane };
		static constexpr const char *CommandName{ Name };
		static constexpr CommandID ID{ FNV1a32Hash(Name) };

		// TODO : move to .cpp
		CommandPacketBase() noexcept
		{
			// TODO : add to registry for mapping ID <-> types
		}

		virtual CommandID GetCommandID() const { return ID; };
		virtual const char* GetCommandName() const { return CommandName; };

		// Each implementation can add members

		static_assert(CommandPacket<CommandPacketBase>);
	};
}

#endif // EARENDIL_CORE_GRAPHICS_COMMAND_COMMAND_H