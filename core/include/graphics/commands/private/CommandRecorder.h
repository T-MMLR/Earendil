#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_RECORDER_H
#define EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_RECORDER_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/Result.h> // EmptyResult
#include <common/memory/ArenaAllocator.h> // ArenaAllocator
#include <common/memory/Alignment.h> // AlignUp_Integral

#include <graphics/commands/ICommand.h> // COMMAND_ALIGNMENT, CommandID, CommandPacketFlags

#include <cstddef> // std::size_t
#include <string> // std::string
#include <string_view> // std::string_view
#include <type_traits> // std::alignment_of_v, std::underlying_type_t, std::is_trivially_destructible_v
#include <utility> // std::to_underlying, std::forward
#include <tuple> // std::ignore
#include <optional> // std::optional
#include <memory> // std::destroy_at

namespace Earendil::Graphics
{
	struct alignas(COMMAND_ALIGNMENT) CommandHeader
	{
	public:
		/**
		 * @brief A short (4 bytes) unique command type identifier of the command packet.
		 * Can be compared with ==.
		 */
		CommandID TypeID;
		std::underlying_type_t<CommandPacketFlags> PacketFlags;
		/**
		 * @brief Size in bytes of the CommandPacket in memory, without this header.
		 */
		std::size_t PacketSizeInBytes;
		// Linked list approach. Using arena offsets addressing rather than pointers so that the memory can be copied, serialized without issues.
		ArenaAllocator::ArenaElementOffset OffsetToNextCommand;
		std::move_only_function<void(void*)> Destructor;
	};

	// Type used to store the debug name length
	using DebugNameLengthType = std::size_t;

	class CommandRecorder final
	{
	public:
		template<CommandPacket T, typename... ArgsType>
		EmptyResult<std::string> EmplaceCommandInternal([[maybe_unused]] std::string_view OptionalDebugName, decltype(CommandHeader::PacketFlags) Flags, ArgsType&& ...Args);

	private:
		static constexpr std::size_t PAGE_SIZE{ 64 * 1024 };
		ArenaAllocator Allocator{ PAGE_SIZE };
		/**
		 * @brief Tracks how many commands were recorded
		 */
		std::size_t CommandCount{ 0 };
		std::optional<ArenaAllocator::ArenaElementOffset> FirstCommand{};
		CommandHeader *LastEmplacedCommand{ nullptr };
	};

	template<CommandPacket T, typename ...ArgsType>
	inline EmptyResult<std::string> CommandRecorder::EmplaceCommandInternal([[maybe_unused]] std::string_view OptionalDebugName, decltype(CommandHeader::PacketFlags) Flags, ArgsType&& ...Args)
	{
		using namespace std::string_literals;

#if defined(EARENDIL_DEBUG)
		if (HasFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME))
		{
			if (OptionalDebugName.empty())
			{
				return Earendil::Error("Command debug name must not be empty."s);
			}
		}
		// If HAS_DEBUG_NAME flag is disabled, check non empty debug name
		else if (!OptionalDebugName.empty())
		{
			// Add HAS_DEBUG_NAME
			Flags = EnableFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME);
		}
#else
		if (HasFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME))
		{
			// Maybe we could log a warning
			Flags = DisableFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME);
		}
#endif
		// With alignment padding afterwards for CommandPacket of type T
		std::size_t size_command_header{ AlignUp_Integral(sizeof(CommandHeader), std::alignment_of_v<T>) };
		std::size_t size_command_packet{ sizeof(T) };

		std::size_t size_debug_data{ 0 };
#if defined(EARENDIL_DEBUG)

		if (HasFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME))
		{
			// If a debug name is needed, add the size of the string length and the size of the string
			std::size_t command_packet_padding{ AlignUp_Integral(sizeof(T), std::alignment_of_v<DebugNameLengthType>) - sizeof(T) };
			size_command_packet += command_packet_padding;

			size_debug_data += sizeof(DebugNameLengthType);
			// No need for alignment, just raw char
			size_debug_data += OptionalDebugName.size();
		}
#else
		ASSERT_EQUAL(size_debug_data, 0);
#endif

		std::size_t total_bytes{ size_command_header + size_command_packet + size_debug_data };
		ASSERT(total_bytes <= ArenaAllocator::DEFAULT_MAX_BLOCK_SIZE_BYTES);

		auto [bytes, offset] = Allocator.Allocate(total_bytes, std::alignment_of_v<CommandHeader>);
		ASSERT(bytes.size_bytes() == total_bytes);
		// TODO : return error
		// TODO : don't use pointer, but use span
		std::byte *ptr{ bytes.data() };
		ASSERT_N_EQUAL(ptr, nullptr);

		CommandHeader *const header{ new (ptr) CommandHeader{
			.TypeID = T::TypeID,
			.PacketFlags = Flags,
			.PacketSizeInBytes = sizeof(T),
			.OffsetToNextCommand = {}
		}};
		// Default : no destructor function (trivially destructible)
		ASSERT(!header->Destructor);

		ptr += size_command_header;

		std::ignore = new (ptr) T(std::forward<ArgsType>(Args)...);

		if constexpr(!std::is_trivially_destructible_v<T>)
		{
			header->Destructor = [](void *p) static noexcept
			{
				std::destroy_at(static_cast<T*>(p));
			};
		}

#if defined(EARENDIL_DEBUG)
		if (HasFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME))
		{
			ptr += size_command_packet;

			std::ignore = new (ptr) DebugNameLengthType(OptionalDebugName.size());
			ptr += sizeof(DebugNameLengthType);
			for (std::size_t i{ 0 }; i < OptionalDebugName.size(); ++i)
			{
				*(reinterpret_cast<char*>(ptr) + i) = OptionalDebugName[i];
			}
		}
#endif

		// Bookeeping : increment command count, link previous command to this one
		CommandCount++;

		if (LastEmplacedCommand)
		{
			ASSERT_EQUAL(LastEmplacedCommand->OffsetToNextCommand, ArenaAllocator::INVALID_OFFSET);
			LastEmplacedCommand->OffsetToNextCommand = offset;
		}

		if (!FirstCommand.has_value())
		{
			ASSERT_EQUAL(CommandCount, 1);
			ASSERT_EQUAL(LastEmplacedCommand, nullptr);
			FirstCommand = offset;
		}
		LastEmplacedCommand = header;
		
		return {};
	}
}

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_RECORDER_H