#pragma once

#ifndef EARENDIL_CORE_COMMON_MEMORY_ARENA_ALLOCATOR_H
#define EARENDIL_CORE_COMMON_MEMORY_ARENA_ALLOCATOR_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Asserts.h> // ASSERT, ASSERT_N_EQUAL
#include <common/NonCopyable.h> // NonCopyable
#include <common/memory/Alignment.h>

#include <cstddef> // std::size_t, std::byte, std::ptrdiff_t
#include <memory> // std::unique_ptr
#include <vector> // std::vector
#include <algorithm> // std::max

namespace Earendil
{
	class ArenaAllocator final : public Earendil::NonCopyable
	{
	public:
		/**
		 * @brief 16KiB
		 */
		static constexpr std::size_t DEFAULT_BLOCK_SIZE_BYTES{ 16 * 1024 };

		EARENDIL_API explicit ArenaAllocator(std::size_t BlockCapacityInBytes = DEFAULT_BLOCK_SIZE_BYTES) noexcept;

		// Movable
		ArenaAllocator(ArenaAllocator&&) noexcept = default;
		ArenaAllocator& operator=(ArenaAllocator&&) noexcept = default;

		[[nodiscard]] EARENDIL_API std::byte* Allocate(std::size_t SizeInBytes, std::size_t Alignment);

		EARENDIL_API void Reset() noexcept;

		// New features to add :
		// - Getter for TotalAllocatedBytes
		// - A way to access any block data
		// A limit, set at construction time or through a Non Type Template Parameter to limit the number of blocks or total allocated bytes

	private:
		struct Block
		{
		public:
			std::unique_ptr<std::byte[]> Data{ nullptr };
			std::size_t ActualCapacityInBytes{ 0 };
			std::size_t UsedBytes{ 0 };
		};

		Block& AllocateBlock(std::size_t NewCapacityInBytes);

	private:
		std::size_t BlockCapacityInBytes{ 0 };
		std::vector<Block> Blocks{};
		std::size_t TotalAllocatedBytes{ 0 };
	};
}

#endif // EARENDIL_CORE_COMMON_MEMORY_ARENA_ALLOCATOR_H