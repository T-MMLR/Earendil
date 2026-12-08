#pragma once

#ifndef EARENDIL_CORE_COMMON_MEMORY_ARENA_ALLOCATOR_H
#define EARENDIL_CORE_COMMON_MEMORY_ARENA_ALLOCATOR_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Asserts.h> // ASSERT, ASSERT_N_EQUAL
#include <common/NonCopyable.h> // NonCopyable
#include <common/memory/Alignment.h>

#include <cstddef> // std::size_t, std::byte, std::ptrdiff_t
#include <cstdint> // std::uint32_t
#include <memory> // std::unique_ptr
#include <vector> // std::vector
#include <algorithm> // std::max
#include <utility> // std::forward, std::pair
#include <limits> // std::numeric_limits
#include <span> // std::span, std::as_writable_bytes

namespace Earendil
{
	using ArenaBlockCountType = std::uint32_t;
	using ArenaBlockSizeType = std::uint32_t;

	struct ArenaElementOffset
	{
	public:
		ArenaBlockCountType BlockIndex{ std::numeric_limits<ArenaBlockCountType>::max() };
		ArenaBlockSizeType Offset{ std::numeric_limits<ArenaBlockSizeType>::max() };

	public:
		bool operator==(const ArenaElementOffset &) const = default;
	};

	static constexpr ArenaElementOffset ARENA_INVALID_OFFSET{};

	class ArenaAllocator final : public Earendil::NonCopyable
	{
	public:
		/**
		 * @brief 16KiB
		 */
		static constexpr ArenaBlockSizeType DEFAULT_MIN_BLOCK_SIZE_BYTES{ 16 * 1024 };
		static constexpr ArenaBlockSizeType DEFAULT_MAX_BLOCK_SIZE_BYTES{ std::numeric_limits<ArenaBlockSizeType>::max() };
		static constexpr ArenaBlockCountType DEFAULT_MAX_BLOCK_COUNT{ std::numeric_limits<ArenaBlockCountType>::max() };

		EARENDIL_API explicit ArenaAllocator(ArenaBlockSizeType MinBlockCapacityInBytes = DEFAULT_MIN_BLOCK_SIZE_BYTES, ArenaBlockCountType MaxBlockCount = DEFAULT_MAX_BLOCK_COUNT) noexcept;

		// Movable
		ArenaAllocator(ArenaAllocator&&) noexcept = default;
		ArenaAllocator& operator=(ArenaAllocator&&) noexcept = default;

		[[nodiscard]] EARENDIL_API std::pair<std::span<std::byte>, ArenaElementOffset> Allocate(ArenaBlockSizeType SizeInBytes, ArenaBlockSizeType Alignment);

		EARENDIL_API void Reset(bool FreeBlocks) noexcept;

		template<typename T, typename... ArgsT>
		T* Emplace(ArgsT&&... Args)
		{
			auto [ptr, integer_offset] = Allocate(sizeof(T), alignof(T));
			return new(ptr.data()) T(std::forward<ArgsT>(Args)...);
		}

		EARENDIL_API std::size_t GetTotalAllocatedBytes() const;
		EARENDIL_API ArenaBlockCountType GetBlockCount() const;
		EARENDIL_API ArenaBlockCountType GetMaximumBlockCount() const;
		EARENDIL_API ArenaBlockSizeType GetBlockSize(ArenaBlockCountType BlockIndex) const;
		EARENDIL_API std::span<const std::byte> GetBlockData(ArenaBlockCountType BlockIndex) const;
		/**
		 * @brief Use std::launder when reading object data after casting to the actual type.
		 * @param Offset 
		 * @return 
		 */
		EARENDIL_API std::byte* GetPointer(ArenaElementOffset Offset);
		EARENDIL_API std::span<const std::byte> GetSpan(ArenaElementOffset Offset);
		// A limit, set at construction time or through a Non Type Template Parameter to limit the number of blocks or total allocated bytes

	private:
		/**
		 * @brief Allocated block of memory.
		 */
		struct Block
		{
		public:
			std::unique_ptr<std::byte[]> Data{ nullptr };
			ArenaBlockSizeType ActualCapacityInBytes{ 0 };
			ArenaBlockSizeType UsedBytes{ 0 };
		};

		bool CanAllocateNewBlock() const;
		Block* AllocateBlock(ArenaBlockSizeType BlockSizeInBytes);

	private:
		ArenaBlockSizeType MinBlockSizeInBytes{ 0 };
		ArenaBlockCountType MaxBlockCount{ 0 };
		std::vector<Block> Blocks{};
		std::size_t TotalAllocatedBytes{ 0 };
	};
}

#endif // EARENDIL_CORE_COMMON_MEMORY_ARENA_ALLOCATOR_H