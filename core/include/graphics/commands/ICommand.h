#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_H
#define EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_H

#include <common/Hash.h>
#include <graphics/commands/CommandExecutionLane.h> // CommandExecutionLaneType

#include <concepts> // std::same_as, std::derived_from
#include <type_traits> // std::is_trivially_destructible_v, std::alignment_of_v
#include <cstdint> // std::uint32_t, std::size_t, std::max_align_t


namespace Earendil::Graphics
{
	// Unique command identifier (opcode), generated from the hash of the command name
	using CommandID = std::uint32_t;

	// Usually 8 bytes
	constexpr std::size_t COMMAND_ALIGNMENT{ std::alignment_of_v<std::max_align_t> };

	class ICommandPacket
	{
	public:
		// Although this is handy, I really don't like bloating the command list with the added vptr. In the future, remove these
		// and force each implementation to provide a DestructCommandPacket(CommandID, void *) method.
		virtual ~ICommandPacket() noexcept = default;
		virtual CommandID GetCommandID() const = 0;
		virtual const char *GetCommandTypeName() const = 0;
	};

	template<typename T>
	concept CommandPacket = requires
	{
		{ T::QueueCompatibility } -> std::same_as<CommandExecutionLaneType>;
		{ T::CommandName } -> std::same_as<const char*>;
		{ T::TypeID } -> std::same_as<CommandID>;
		requires std::alignment_of_v<T> == COMMAND_ALIGNMENT;
		requires std::derived_from<T, ICommandPacket>;
	};

	template<CommandExecutionLaneType MaxSupportedLane, const char *Name>
	class alignas(COMMAND_ALIGNMENT) CommandPacketBase : public ICommandPacket
	{
	public:
		static constexpr CommandExecutionLaneType QueueCompatibility{ MaxSupportedLane };
		static constexpr const char *CommandName{ Name };
		static constexpr CommandID TypeID{ FNV1a32Hash(Name) };

		virtual CommandID GetCommandID() const override final { return TypeID; };
		virtual const char* GetCommandTypeName() const override final { return CommandName; };

		// Each implementation can add members

		static_assert(CommandPacket<CommandPacketBase>);
	};
}

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_H