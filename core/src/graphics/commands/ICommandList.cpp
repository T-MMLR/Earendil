#include <graphics/commands/ICommandList.h>

#include <common/Logger.h> // LOG_WARN, LOG_ERROR_BREAK
#include <graphics/commands/ICommandEncoder.h> // ICommandEncoder
#include <graphics/commands/types/CommandProfilingEventMarker.h> // CommandProfilingEventMarker
#include <graphics/commands/types/CommandGPUSyncPoint.h> // CommandGPUSyncPoint
#include <graphics/GraphicsProfiler.h> // GraphicsProfiler

using namespace Earendil::Graphics;

ICommandList::ICommandList(bool ImmediateExecution, CommandExecutionLaneType MaxCompatibility, CommandListExecutionHint ExecutionHint, bool AllowProfilingMarkers) noexcept : MaxCompatibleLane{ MaxCompatibility }, Execution{ ExecutionHint }, Recorder{}, IsImmediateExecution{ImmediateExecution}, IsRecordingCommands{false}, ProfilingMarkers{AllowProfilingMarkers}
{
}

void ICommandList::Begin(ICommandEncoder& BackingAllocator)
{
	// Calling Begin while the command list is already recording is invalid
	ASSERT(!IsRecording());
	// Calling Begin while the command list still has commands that haven't been executed or flushed is invalid
	ASSERT(GetCommandCount() == 0);

	IsRecordingCommands = true;
	BeginImpl(BackingAllocator);
}

void ICommandList::Close()
{
	// Calling Close while the command list is already closed is invalid
	ASSERT(IsRecording());

	if (!IsImmediate())
	{
		// Calling Close while the non immediate command list has no commands is valid but should be logged as a warning
		if (GetCommandCount() == 0)
		{
			LOG_WARN(COMMAND_LIST_LOGGER, "Closed empty command list {}.", GetDebugName());
		}
		else
		{
			// If not immediately executed (in which case all commands are already executed), translates all commands
			TranslateDeferredCommands();
		}
	}

	ASSERT_EQUAL(Recorder.HasAnyCommand(), false);

	IsRecordingCommands = false;
	CloseImpl();
}

bool ICommandList::SupportsCommandType(CommandID TypeID) const
{
	if (TypeID == Earendil::Graphics::Commands::CommandProfilingEventMarker::TypeID)
	{
		return true;
	}
	return SupportsCommandTypeImpl(TypeID);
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
	return IsImmediate() ? ImmediateCommandsCount : Recorder.GetCommandCount();
}

std::size_t ICommandList::GetSizeInBytes() const
{
	if (IsImmediate())
	{
		return 0;
	}

	return Recorder.GetUnderlyingAllocator().GetTotalAllocatedBytes();;
}

CommandExecutionLaneType ICommandList::GetCompatibleLane() const
{
	return MaxCompatibleLane;
}

CommandListExecutionHint ICommandList::GetExecutionHint() const
{
	return Execution;
}

bool ICommandList::AllowsProfilingMarkers() const
{
	return ProfilingMarkers;
}


void ICommandList::ExecuteCommandProfilingEventMarker(const Commands::CommandProfilingEventMarker& Command)
{
	if (!GraphicsProfiler::IsEnabled() || GraphicsProfiler::IsAnyProfilerAvailable())
	{
		return;
	}

	switch (Command.Type)
	{
	case Commands::ProfilingEventType::BEGIN_EVENT:
		GraphicsProfiler::BeginGPUEvent(*this, Command.EventName);
		break;
	case Commands::ProfilingEventType::END_EVENT:
		GraphicsProfiler::EndGPUEvent(*this, Command.EventName);
		break;
	case Commands::ProfilingEventType::MARKER:
		GraphicsProfiler::SetGPUMarker(*this, Command.EventName);
		break;
	default:
		UNREACHEABLE();
		LOG_ERROR_BREAK(COMMAND_LIST_LOGGER, "Unsupported CommandProfilingEventMarker event type.");
		return;
	}
}

void ICommandList::ExecuteCommandPacket(const Earendil::Graphics::CommandID& ID, std::span<const std::byte> PacketData)
{
	// Normally this has already been checked
	ASSERT_DEBUG(SupportsCommandTypeImpl(ID));
	if (ID == Commands::CommandProfilingEventMarker::TypeID)
	{
		if (PacketData.size() < sizeof(Commands::CommandProfilingEventMarker))
		{
			LOG_ERROR_BREAK(COMMAND_LIST_LOGGER, "Found packet data with size {}b (instead of {}b) while executing command packet of type {}.", PacketData.size(), sizeof(Commands::CommandProfilingEventMarker), ID);
			return;
		}

		const Commands::CommandProfilingEventMarker* const command{ reinterpret_cast<const Commands::CommandProfilingEventMarker*>(PacketData.data()) };
		ExecuteCommandProfilingEventMarker(*command);
		return;
	}
	ExecuteCommandPacketImpl(ID, PacketData);
}

void ICommandList::TranslateDeferredCommands()
{
	ASSERT(!IsImmediate());
	ASSERT(IsRecording());

	auto func = [](const CommandHeader& Header, std::span<std::byte> Packet, std::string_view OptionalDebugName, void *UserData) static {
		ICommandList *self{ static_cast<ICommandList*>(UserData) };
		// CommandProfilingEventMarker is always supported
		if (Header.TypeID != Earendil::Graphics::Commands::CommandProfilingEventMarker::TypeID)
		{
			ASSERT_DEBUG(self->SupportsCommandTypeImpl(Header.TypeID));
		}

		self->ExecuteCommandPacket(Header.TypeID, Packet);
		// Call destructor manually
		ICommandPacket *base{ reinterpret_cast<ICommandPacket*>(Packet.data()) };
		base->~ICommandPacket();
	};

	Recorder.ForEachCommand(func, this);
	Recorder.Reset();
}
