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
	class ArenaAllocator final : public Earendil::NonCopyable
	{
	public:
		using BlockCountType = std::uint32_t;
		using BlockSizeType = std::uint32_t;

		struct ArenaElementOffset
		{
		public:
			BlockCountType BlockIndex{ std::numeric_limits<BlockCountType>::max() };
			BlockSizeType Offset{ std::numeric_limits<BlockSizeType>::max() };

			bool operator==(const ArenaElementOffset&) const = default;
		};

		static constexpr ArenaElementOffset INVALID_OFFSET{};

		/**
		 * @brief 16KiB
		 */
		static constexpr BlockSizeType DEFAULT_MIN_BLOCK_SIZE_BYTES{ 16 * 1024 };
		static constexpr BlockSizeType DEFAULT_MAX_BLOCK_SIZE_BYTES{ std::numeric_limits<BlockSizeType>::max() };
		static constexpr BlockCountType DEFAULT_MAX_BLOCK_COUNT{ std::numeric_limits<BlockCountType>::max() };

		EARENDIL_API explicit ArenaAllocator(BlockSizeType MinBlockCapacityInBytes = DEFAULT_MIN_BLOCK_SIZE_BYTES, BlockCountType MaxBlockCount = DEFAULT_MAX_BLOCK_COUNT) noexcept;

		// Movable
		ArenaAllocator(ArenaAllocator&&) noexcept = default;
		ArenaAllocator& operator=(ArenaAllocator&&) noexcept = default;

		[[nodiscard]] EARENDIL_API std::pair<std::span<std::byte>, ArenaElementOffset> Allocate(BlockSizeType SizeInBytes, BlockSizeType Alignment);

		EARENDIL_API void Reset(bool FreeBlocks) noexcept;

		template<typename T, typename... ArgsT>
		T* Emplace(ArgsT&&... Args)
		{
			auto [ptr, integer_offset] = Allocate(sizeof(T), alignof(T));
			return new(ptr) T(std::forward<ArgsT>(Args)...);
		}

		EARENDIL_API std::size_t GetTotalAllocatedBytes() const;
		EARENDIL_API BlockCountType GetBlockCount() const;
		EARENDIL_API BlockCountType GetMaximumBlockCount() const;
		EARENDIL_API BlockSizeType GetBlockSize(BlockCountType BlockIndex) const;
		EARENDIL_API std::span<const std::byte> GetBlockData(BlockCountType BlockIndex) const;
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
			BlockSizeType ActualCapacityInBytes{ 0 };
			BlockSizeType UsedBytes{ 0 };
		};

		bool CanAllocateNewBlock() const;
		Block* AllocateBlock(BlockSizeType BlockSizeInBytes);

	private:
		BlockSizeType MinBlockSizeInBytes{ 0 };
		BlockCountType MaxBlockCount{ 0 };
		std::vector<Block> Blocks{};
		std::size_t TotalAllocatedBytes{ 0 };
	};
}

#endif // EARENDIL_CORE_COMMON_MEMORY_ARENA_ALLOCATOR_H