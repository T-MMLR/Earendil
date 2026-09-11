#include <graphics/commands/ICommandList.h>

#include <graphics/commands/ICommandEncoder.h> // ICommandEncoder

using namespace Earendil::Graphics;

ICommandList::ICommandList(bool ImmediateExecution, CommandExecutionLaneType MaxCompatibility) noexcept : IsImmediateExecution{ ImmediateExecution }, MaxCompatibleLane{ MaxCompatibility }
{
	// TODO : fix constructor missing initializations
}

void ICommandList::Begin(ICommandEncoder& BackingAllocator)
{
	// Calling Begin while the command list is already recording is invalid
	ASSERT(!IsRecording());
	// Calling Begin while the command list still has commands that haven't been executed or flushed is invalid
	ASSERT(GetCommandCount() == 0);

	IsRecordingCommands = true;
	OnBegin(BackingAllocator);
}

void ICommandList::Close()
{
	// Calling Close while the command list is already closed is invalid
	ASSERT(IsRecording());

	if (!IsImmediateExecution)
	{
		// Calling Close while the non immediate command list has no commands is valid but should be logged as a warning
		if (GetCommandCount() == 0)
		{
			// TODO : log warning
		}
		
		// If not immediately executed (in which case all commands are already executed), translates all commands
		TranslateDeferredCommands();

		DeferredCommandBufferSize = 0;
		CommandCount = 0;
		DeferredCommandBuffer.clear();
	}

	ASSERT_EQUAL(DeferredCommandBufferSize, 0);
	ASSERT_EQUAL(GetCommandCount(), 0);
	ASSERT(DeferredCommandBuffer.empty());

	IsRecordingCommands = false;
	OnClose();
}

bool ICommandList::IsImmediate() const
{
	return IsImmediateExecution;
}

bool ICommandList::IsRecording() const
{
	return IsRecordingCommands;
}

std::size_t ICommandList::GetCommandCount() const
{
	return CommandCount;
}

std::size_t ICommandList::GetSizeInBytes() const
{
	if (IsImmediateExecution)
	{
		ASSERT_EQUAL(DeferredCommandBufferSize, 0);
	}
	// The actual storage vector might be larger to preallocate data or to avoid new commands causing reallocation
	ASSERT(DeferredCommandBufferSize <= DeferredCommandBuffer.size());
	return DeferredCommandBufferSize;
}

CommandExecutionLaneType ICommandList::GetCompatibleLane() const
{
	return MaxCompatibleLane;
}

void ICommandList::TranslateDeferredCommands()
{
	ASSERT(!IsImmediateExecution);
	ASSERT(IsRecording());

	const std::byte *const start_ptr{ DeferredCommandBuffer.data() };
	const std::byte *const end_ptr{ start_ptr + DeferredCommandBufferSize };
	const std::byte *ptr{ start_ptr };

	std::size_t command_index{ 0 };

	// Avoids integer underflow :
	// - end_ptr is always >= ptr (no underflow during subtraction)
	while ((end_ptr - ptr) >= static_cast<std::ptrdiff_t>(sizeof(CommandHeader)))
	{
		ASSERT(command_index < CommandCount);
		const CommandHeader *const header{ reinterpret_cast<const CommandHeader *>(ptr) };

		// Full packet : header + data
		const std::size_t total_chunk_size{ sizeof(CommandHeader) + header->PacketSize };
		ASSERT(static_cast<std::size_t>(end_ptr - ptr) >= total_chunk_size);

		ptr += sizeof(CommandHeader);

		ASSERT_DEBUG(SupportsCommandType(header->TypeID));
		ExecuteCommandPacket(header->TypeID, ptr);
		// Call destructor manually
		const ICommandPacket *base{ reinterpret_cast<const ICommandPacket*>(ptr) };
		base->~ICommandPacket();

		ptr += header->PacketSize;
		++command_index;
	}
}
