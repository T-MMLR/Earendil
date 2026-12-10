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
#include <type_traits> // std::alignment_of_v, std::underlying_type_t, std::is_trivially_destructible_v, std::is_trivially_copyable_v
#include <utility> // std::to_underlying, std::forward
#include <tuple> // std::ignore
#include <optional> // std::optional
#include <memory> // std::destroy_at
#include <new> // std::launder
#include <bit> // std::bit_cast
#include <cstdint> // std::uint16_t
#include <limits> // std::numeric_limits

namespace Earendil::Graphics
{

	using CommandPacketDestructor = void(*)(void*) noexcept;

	/**
	 * @brief The command header stores runtime information about a recorded command packet.
	 */
	struct alignas(COMMAND_ALIGNMENT) CommandHeader
	{
	public:
		/**
		 * @brief A short (4 bytes) unique command type identifier of the command packet.
		 * Can be compared with ==.
		 */
		CommandID TypeID;
		/**
		 * @brief Packet state bit flags.
		 */
		std::underlying_type_t<CommandPacketFlags> PacketFlags;
		/**
		 * @brief Size in bytes of the CommandPacket in memory, without this header and any additionnal padding afterwards.
		 * As obtained with sizeof(T) where T is the actual CommandPacket type.
		 */
		std::size_t PacketSizeInBytes;
		/**
		 * @brief Commands are stored in an arena allocator (also known as bump or linear allocator).
		 * It allocates memory in large chunks called blocks. Blocks may not be contiguous in memory.
		 * 
		 * Since commands have to be processes in order, we need a way to retrieve them all, preserving insertion order.
		 * Instead of maintaining an extra data structure (like an std::vector of pointers to each CommandHeader), I chose
		 * a linked list approach. Each command just stores the offset to the next one or an invalid offset for the last one.
		 */
		ArenaElementOffset OffsetToNextCommand;
		CommandPacketDestructor Destructor;
	};

	static_assert(std::is_trivially_destructible_v<CommandHeader>);
	static_assert(std::is_trivially_copyable_v<CommandHeader>);

	// Type used to store the debug name length
	using DebugNameLengthType = std::uint16_t;

	/**
	 * @brief The CommandRecorder is a utility container that stores, and manages allocation of commands.
	 * Its responsibilities are :
	 * - Create new CommandPacket of any compatible type, and store any extra data (flags, debug names)
	 * - Provide a way to iterate through the recorded commands
	 * - Allow to reset (free memory and call CommandPacket destructors) the recorded data
	 * 
	 * It doesn't concern with :
	 * - Command execution
	 * - Graphics resources
	 * - Underlying API calls
	 * - Checking command type support or flag validity
	 * 
	 * It is essentially a linkedlist implementation that uses an ArenaAllocator as its backing memory allocator.
	 * It is in a /private/ directory as it shouldn't be exposed to users. That's also why the symbols are not exported with EARENDIL_API
	 */
	class CommandRecorder final
	{
	public:
		/**
		 * @brief Calls Reset.
		 */
		EARENDIL_API ~CommandRecorder() noexcept;

		/**
		 * @brief Emplaces a new command packet.
		 * @tparam ...ArgsType The construction arguments types for the CommandPacket T constructor.
		 * @tparam T The command packet type, requiring concept CommandPacket<T>.
		 * @param OptionalDebugName Debug name, if non-empty and EARENDIL_DEBUG is defined, also pass in flag HAS_DEBUG_NAME. Otherwise, keep empty. Can be a temporary std::string, as the value will be copied immediately within the lifetime if the temporary.
		 * @param Flags Bit flags of type CommandPacketFlags. Default can be 0 for NONE.
		 * @param ...Args The construction arguments for the CommandPacket T constructor.
		 * @return An error if something went wrong during the allocation of the command packet.
		 */
		template<CommandPacket T, typename... ArgsType>
		EmptyResult<std::string> EmplaceCommand([[maybe_unused]] std::string_view OptionalDebugName, decltype(CommandHeader::PacketFlags) Flags, ArgsType&& ...Args);

		/**
		 * @brief
		 * @tparam SelfT
		 * @tparam Func A functor object. Parameters : CommandHeader, std::span<std::byte> raw packet data, std::string_view optional debug name, UserData void ptr
		 * @param Self Deducing this/explicit object parameter.
		 * @param Functor A functor object type. Parameters : CommandID command type ID, std::span<std::byte> raw packet data, std::string_view optional debug name, UserData void ptr
		 * @param UserData Arbitrary user data, usually the caller method's this pointer.
		 */
		template<typename SelfT, typename Func>
		void ForEachCommand(this SelfT&& Self, Func&& Functor, void *UserData);

		EARENDIL_API bool HasAnyCommand() const;
		EARENDIL_API std::size_t GetCommandCount() const;

		/**
		 * @brief Reset calls the command packets destructors, frees the allocator memory and sets all member variable to their default value.
		 * Reset is automatically called in the destructor.
		 */
		EARENDIL_API void Reset();

		EARENDIL_API const ArenaAllocator& GetUnderlyingAllocator() const;
	private:
		static constexpr std::size_t PAGE_SIZE{ 64 * 1024 };
		ArenaAllocator Allocator{ PAGE_SIZE };
		/**
		 * @brief Tracks how many commands were recorded
		 */
		std::size_t CommandCount{ 0 };
		std::optional<ArenaElementOffset> FirstCommand{};
		CommandHeader *LastEmplacedCommand{ nullptr };
	};

	template<CommandPacket T, typename ...ArgsType>
	inline EmptyResult<std::string> CommandRecorder::EmplaceCommand([[maybe_unused]] std::string_view OptionalDebugName, decltype(CommandHeader::PacketFlags) Flags, ArgsType&& ...Args)
	{
		using namespace std::string_literals;

#if defined(EARENDIL_DEBUG)
		ASSERT(HasFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME) ^ OptionalDebugName.empty());
		if (!OptionalDebugName.empty())
		{
			ASSERT(OptionalDebugName.size() <= std::numeric_limits<DebugNameLengthType>::max());
		}
#else
		ASSERT(!HasFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME));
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
		if (bytes.data() == nullptr || bytes.size_bytes() == 0)
		{
			return Earendil::Error("Could not allocate memory."s);
		}
		ASSERT(bytes.size_bytes() == total_bytes);
		// TODO : don't use pointer, but use span
		std::byte *ptr{ bytes.data() };
		ASSERT_N_EQUAL(ptr, nullptr);

		CommandHeader *const header{ new (ptr) CommandHeader{
			.TypeID = T::TypeID,
			.PacketFlags = Flags,
			.PacketSizeInBytes = sizeof(T),
			.OffsetToNextCommand = {},
			// Since this is a captureless lambda, the unary "+" operator forces the lambda to be converted to a function pointer, removing the need for a cast
			.Destructor = CommandPacketNeedsDestructor<T> ? +[](void* p) static noexcept { std::destroy_at(static_cast<T*>(p)); } : nullptr
		}};

		ptr += size_command_header;

		std::ignore = new (ptr) T(std::forward<ArgsType>(Args)...);

#if defined(EARENDIL_DEBUG)
		if (HasFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME))
		{
			ptr += size_command_packet;

			std::ignore = new (ptr) DebugNameLengthType(static_cast<DebugNameLengthType>(OptionalDebugName.size()));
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
			ASSERT_EQUAL(LastEmplacedCommand->OffsetToNextCommand, ARENA_INVALID_OFFSET);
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

	template<typename SelfT, typename Func>
	inline void CommandRecorder::ForEachCommand(this SelfT&& Self, Func&& Functor, void *UserData)
	{
		if (!Self.HasAnyCommand())
		{
			return;
		}

		ASSERT(Self.FirstCommand.has_value());
		ArenaElementOffset current_offset{ Self.FirstCommand.value() };
		ASSERT_N_EQUAL(current_offset, ARENA_INVALID_OFFSET);
		std::size_t command_index{ 0 };
		while (current_offset != ARENA_INVALID_OFFSET)
		{
			ASSERT(command_index < Self.CommandCount);
			std::byte *ptr{ Self.Allocator.GetPointer(current_offset) };
			ASSERT_N_EQUAL(ptr, nullptr);
			CommandHeader *header{ std::launder<CommandHeader>(std::bit_cast<CommandHeader*>(ptr)) };
			ptr += sizeof(*header);
			ptr = AlignUp_Pointer(ptr, COMMAND_ALIGNMENT);

			std::span<std::byte> packet_data{ ptr, header->PacketSizeInBytes };
			std::string_view optional_debug_name{};
#if defined(EARENDIL_DEBUG)
			if (HasFlag(header->PacketFlags, CommandPacketFlags::HAS_DEBUG_NAME))
			{
				ptr += header->PacketSizeInBytes;
				ptr = AlignUp_Pointer(ptr, std::alignment_of_v<DebugNameLengthType>);
				DebugNameLengthType str_length{ *std::launder<DebugNameLengthType>(std::bit_cast<DebugNameLengthType*>(ptr)) };
				ASSERT(str_length > 0);
				ptr += sizeof(str_length);
				optional_debug_name = std::string_view(std::bit_cast<char*>(ptr), static_cast<std::size_t>(str_length));
			}
#else
			ASSERT_EQUAL(HasFlag(header->PacketFlags, CommandPacketFlags::HAS_DEBUG_NAME), false);
#endif

			Functor(*header, packet_data, optional_debug_name, UserData);

			current_offset = header->OffsetToNextCommand;
			++command_index;
		}
	}
}

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_RECORDER_H