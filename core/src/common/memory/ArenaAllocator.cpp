#include <common/memory/ArenaAllocator.h>

using namespace Earendil;

ArenaAllocator::ArenaAllocator(std::size_t BlockCapacityInBytes/* = DEFAULT_BLOCK_SIZE_BYTES*/) noexcept : BlockCapacityInBytes{BlockCapacityInBytes}
{
	ASSERT(BlockCapacityInBytes > 0);
}

std::byte* ArenaAllocator::Allocate(std::size_t SizeInBytes, std::size_t Alignment)
{
	ASSERT(SizeInBytes > 0);
	ASSERT(Alignment > 0);

	const std::size_t required_bytes{ SizeInBytes + (Alignment - 1) };
	Block *current_block{ nullptr };
	std::byte *allocated_data_ptr{ nullptr };

	if (Blocks.empty())
	{
		// Allocate a block that, at least fits the wanted allocation required_bytes (worst case alignment scenario)
		current_block = &AllocateBlock(required_bytes);
	}
	else
	{
		current_block = &Blocks.back();
		ASSERT_N_EQUAL(current_block, nullptr);
		allocated_data_ptr = current_block->Data.get() + current_block->UsedBytes;
		allocated_data_ptr = AlignUp_Pointer(allocated_data_ptr, Alignment);

		if (allocated_data_ptr + SizeInBytes > current_block->Data.get() + current_block->ActualCapacityInBytes)
		{
			current_block = &AllocateBlock(required_bytes);
			allocated_data_ptr = nullptr;
		}
	}

	ASSERT_N_EQUAL(current_block, nullptr);
	if (!allocated_data_ptr)
	{
		allocated_data_ptr = current_block->Data.get() + current_block->UsedBytes;
		allocated_data_ptr = AlignUp_Pointer(allocated_data_ptr, Alignment);
	}


	// Including padding
	std::ptrdiff_t new_allocated_size{ (allocated_data_ptr + SizeInBytes) - (current_block->Data.get() + current_block->UsedBytes) };
	ASSERT(new_allocated_size >= SizeInBytes && new_allocated_size <= required_bytes);
	current_block->UsedBytes += new_allocated_size;
	TotalAllocatedBytes += new_allocated_size;

	return allocated_data_ptr;
}

void ArenaAllocator::Reset() noexcept
{
	for (Block &block : Blocks)
	{
		block.UsedBytes = 0;
	}
	TotalAllocatedBytes = 0;
}

ArenaAllocator::Block& ArenaAllocator::AllocateBlock(std::size_t NewCapacityInBytes)
{
	ASSERT(NewCapacityInBytes > 0);
	const std::size_t block_size{ std::max(BlockCapacityInBytes, NewCapacityInBytes) };
	Blocks.push_back(Block{
		.Data = std::make_unique<std::byte[]>(block_size),
		.ActualCapacityInBytes = block_size,
		.UsedBytes = 0
		});
	return Blocks.back();
}
