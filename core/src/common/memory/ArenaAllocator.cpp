#include <common/memory/ArenaAllocator.h>

using namespace Earendil;

ArenaAllocator::ArenaAllocator(std::uint32_t MinBlockCapacityInBytes/* = DEFAULT_BLOCK_SIZE_BYTES*/, ArenaBlockCountType MaxBlockCount/* = DEFAULT_MAX_BLOCK_COUNT*/) noexcept : MinBlockSizeInBytes{MinBlockCapacityInBytes}, MaxBlockCount{ MaxBlockCount }
{
	ASSERT(MinBlockCapacityInBytes > 0);
	ASSERT(MaxBlockCount > 0);
}

std::pair<std::span<std::byte>, ArenaElementOffset> ArenaAllocator::Allocate(ArenaBlockSizeType SizeInBytes, ArenaBlockSizeType Alignment)
{
	ASSERT(SizeInBytes > 0);
	ASSERT(Alignment > 0);

	const ArenaBlockSizeType required_bytes{ SizeInBytes + (Alignment - 1) };

	Block *current_block{ nullptr };
	std::byte *allocated_data_ptr{ nullptr };
	if (Blocks.empty())
	{
		// Allocate a block that, at least fits the wanted allocation required_bytes (worst case alignment scenario)
		current_block = AllocateBlock(required_bytes);
	}
	else
	{
		current_block = &Blocks.back();
		ASSERT_N_EQUAL(current_block, nullptr);
		allocated_data_ptr = current_block->Data.get() + current_block->UsedBytes;
		allocated_data_ptr = AlignUp_Pointer(allocated_data_ptr, Alignment);

		if (allocated_data_ptr + SizeInBytes > current_block->Data.get() + current_block->ActualCapacityInBytes)
		{
			current_block = AllocateBlock(required_bytes);
			allocated_data_ptr = nullptr;
		}
	}

	if (current_block == nullptr)
	{
		// Max block count reached !
		return std::make_pair(std::span<std::byte>{}, ARENA_INVALID_OFFSET);
	}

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

	ArenaBlockCountType block_index{ static_cast<ArenaBlockCountType>(Blocks.size() - 1) };
	ArenaBlockSizeType block_offset{ static_cast<ArenaBlockSizeType>(allocated_data_ptr - current_block->Data.get()) };

	return std::make_pair(std::span{ allocated_data_ptr, SizeInBytes }, ArenaElementOffset{ .BlockIndex=block_index, .Offset=block_offset });
}

void ArenaAllocator::Reset(bool FreeBlocks) noexcept
{
	if (FreeBlocks)
	{
		Blocks.clear();
	}
	else
	{
		for (Block &block : Blocks)
		{
			block.UsedBytes = 0;
		}
	}
	TotalAllocatedBytes = 0;
}

std::size_t ArenaAllocator::GetTotalAllocatedBytes() const
{
	return TotalAllocatedBytes;
}

ArenaBlockCountType ArenaAllocator::GetBlockCount() const
{
	ASSERT(Blocks.size() <= DEFAULT_MAX_BLOCK_COUNT);
	return static_cast<ArenaBlockCountType>(Blocks.size());
}

ArenaBlockCountType ArenaAllocator::GetMaximumBlockCount() const
{
	return MaxBlockCount;
}

ArenaBlockSizeType ArenaAllocator::GetBlockSize(ArenaBlockCountType BlockIndex) const
{
	ASSERT(BlockIndex < GetBlockCount());
	return Blocks[BlockIndex].ActualCapacityInBytes;
}

std::span<const std::byte> ArenaAllocator::GetBlockData(ArenaBlockCountType BlockIndex) const
{
	ASSERT(BlockIndex < GetBlockCount());
	const Block &block{ Blocks[BlockIndex] };

	return std::span<std::byte>{ block.Data.get(), block.UsedBytes };
}

std::byte* ArenaAllocator::GetPointer(ArenaElementOffset Offset)
{
	ASSERT(Offset.BlockIndex < GetBlockCount());
	Block& block{ Blocks[Offset.BlockIndex] };
	ASSERT(Offset.Offset < block.ActualCapacityInBytes);
	ASSERT(Offset.Offset < block.UsedBytes);
	return block.Data.get() + Offset.Offset;
}

std::span<const std::byte> ArenaAllocator::GetSpan(ArenaElementOffset Offset)
{
	ASSERT(Offset.BlockIndex < GetBlockCount());
	Block& block{ Blocks[Offset.BlockIndex] };
	ASSERT(Offset.Offset < block.ActualCapacityInBytes);
	ASSERT(Offset.Offset < block.UsedBytes);
	ArenaBlockSizeType span_size{ block.UsedBytes - Offset.Offset };
	return std::span<std::byte>{ block.Data.get() + Offset.Offset, span_size };
}


bool ArenaAllocator::CanAllocateNewBlock() const
{
	return Blocks.size() < DEFAULT_MAX_BLOCK_COUNT;
}

ArenaAllocator::Block* ArenaAllocator::AllocateBlock(ArenaBlockSizeType BlockSizeInBytes)
{
	ASSERT(BlockSizeInBytes > 0);

	if (!CanAllocateNewBlock())
	{
		return nullptr;
	}

	const ArenaBlockSizeType block_size{ std::max(MinBlockSizeInBytes, BlockSizeInBytes) };
	Blocks.push_back(Block{
		.Data = std::make_unique<std::byte[]>(block_size),
		.ActualCapacityInBytes = block_size,
		.UsedBytes = 0
		});
	return &Blocks.back();
}
