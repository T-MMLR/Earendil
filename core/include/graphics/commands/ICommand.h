#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_H
#define EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_H

#include <common/Hash.h>
#include <common/Bitflag.h> // BitFlag
#include <graphics/commands/CommandCommon.h> // ExecutionDomain

#include <concepts> // std::same_as, std::derived_from
#include <type_traits> // std::is_trivially_destructible_v, std::alignment_of_v, std::remove_cvref_t, std::underlying_type_t
#include <utility> // std::to_underlying
#include <cstddef> // std::size_t
#include <cstdint> // std::uint32_t, std::max_align_t
#include <algorithm> // std::copy_n


namespace Earendil::Graphics
{
	// Unique command identifier (opcode), generated from the hash of the command name. Lightweight enough (32 bits) so that it should always be passed by value.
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

	template<std::size_t N>
	class CommandTypeName
	{
	public:
		// Everything must be public because CommandTypeName will be used as a non type template parameter (NTTP), it must be structural (all base classes and non-static data members are public and non-mutable)
		// It must be initialized
		char Data[N]{};

	public:
		/* implicit */ constexpr CommandTypeName(const char(&Name)[N])
		{
			std::copy_n(Name, N, Data);
		}

		/* implicit */ constexpr operator const char*() const
		{
			return Data;
		}

		/* implicit */ constexpr operator const std::string_view() const
		{
			return std::string_view{ Data, N };
		}
	};

	// If CTAD fails, use this deduction guide
	template<std::size_t N>
	CommandTypeName(const char(&)[N]) -> CommandTypeName<N>;

	template<typename T>
	concept CommandPacket = requires
	{
		requires std::same_as<std::remove_cvref_t<decltype(T::ExecutionCompatibility)>, std::underlying_type_t<ExecutionDomain>>;
		requires std::same_as<std::remove_cvref_t<decltype(T::CommandName)>, const char*>;
		requires std::same_as<std::remove_cvref_t<decltype(T::TypeID)>, CommandID>;
		requires std::alignment_of_v<T> == COMMAND_ALIGNMENT;
		requires std::derived_from<T, ICommandPacket>;
	};

	template<CommandPacket T>
	constexpr bool CommandPacketNeedsDestructor{ !std::is_trivially_destructible_v<T> };

	// Unfortunately, we can't use string literals ("MyCommandName") as non-type template parameter.
	// We need a wrapper type (CommandTypeName), which is implicitely convertible for ease of use.
	template<ExecutionDomain CompatibleDomains, auto Name>
	class alignas(COMMAND_ALIGNMENT) CommandPacketBase : public ICommandPacket
	{
	public:
		static constexpr std::underlying_type_t<ExecutionDomain> ExecutionCompatibility{ std::to_underlying(CompatibleDomains) };
		static constexpr const char *CommandName{ Name };
		static constexpr CommandID TypeID{ FNV1a32Hash(Name) };

		virtual CommandID GetCommandID() const override final { return TypeID; };
		virtual const char* GetCommandTypeName() const override final { return CommandName; };

		// Each implementation can add members

		// We can't call the static_assert here as the specialization is not defined yet, resulting in a compilation error but creators of new classes are encouraged to use this static_assert for their own class definitions
		// static_assert(CommandPacket<CommandPacketBase>);
	};
}

namespace Earendil::Graphics
{
	// The bitflag support operators are defined below, in the global namespace
	enum class CommandPacketFlags : std::uint32_t
	{
		NONE = 0,
		// I am not a fan of stripping whole symbols, constants or functions with #if defined. This is defined in all build targets but shouldn't have any effect
		HAS_DEBUG_NAME = 1 << 0
	};
}

// Global namespace
ENUM_BITFLAG_OPERATORS(Earendil::Graphics::CommandPacketFlags)

static_assert(Earendil::BitFlag<Earendil::Graphics::CommandPacketFlags>);

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_H