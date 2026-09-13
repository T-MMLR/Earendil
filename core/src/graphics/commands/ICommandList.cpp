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

void ICommandList::HelperSerializeString(std::span<std::byte> RawBuffer, std::string_view String)
{
	ASSERT(!String.empty());
	ASSERT(RawBuffer.size() >= sizeof(DebugNameLengthType) + String.size());

	std::ignore = new (RawBuffer.data()) DebugNameLengthType(String.size());
	for (std::size_t i{ 0 }; i < String.size(); ++i)
	{
		*(reinterpret_cast<char*>(RawBuffer.data()) + sizeof(DebugNameLengthType) + i) = String[i];
	}
}

void ICommandList::TranslateDeferredCommands()
{
	ASSERT(!IsImmediate());
	ASSERT(IsRecording());

	auto func = [](CommandID TypeID, std::span<std::byte> Packet, std::string_view OptionalDebugName, void *UserData) static {
		ICommandList *self{ static_cast<ICommandList*>(UserData) };
		ASSERT_DEBUG(self->SupportsCommandType(TypeID));
		self->ExecuteCommandPacket(TypeID, Packet);
		// Call destructor manually
		ICommandPacket *base{ reinterpret_cast<ICommandPacket*>(Packet.data()) };
		base->~ICommandPacket();
	};

	ForEachCommand(func, this);

	DeferredCommandBufferSize = 0;
	CommandCount = 0;
	DeferredCommandBuffer.clear();
}
