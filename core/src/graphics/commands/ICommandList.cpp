#include <graphics/commands/ICommandList.h>

using namespace Earendil::Graphics;

ICommandList::ICommandList(bool ImmediateExecution) noexcept : IsImmediateExecution{ ImmediateExecution }
{
}

void ICommandList::Begin()
{
	// Calling Begin while the command list is already recording is invalid
	ASSERT(!IsRecording());
	// Calling Begin while the command list still has commands that haven't been executed or flushed is invalid
	ASSERT(GetCommandCount() == 0);

	IsRecordingCommands = true;
	OnBegin();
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
		ExecuteAllCommands();
	}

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

void ICommandList::ExecuteAllCommands()
{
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

		ptr += header->PacketSize;
		++command_index;
	}
}
