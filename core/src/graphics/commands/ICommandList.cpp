#include <graphics/commands/ICommandList.h>

#include <common/Logger.h> // LOG_WARN, LOG_ERROR_BREAK
#include <graphics/commands/ICommandEncoder.h> // ICommandEncoder
#include <graphics/commands/types/CommandProfilingEventMarker.h> // CommandProfilingEventMarker
#include <graphics/commands/types/CommandGPUSyncPoint.h> // CommandGPUSyncPoint
#include <graphics/GraphicsProfiler.h> // GraphicsProfiler

using namespace Earendil::Graphics;

ICommandList::ICommandList(bool ImmediateExecution, CommandExecutionLaneType MaxCompatibility, CommandListExecutionHint ExecutionHint, bool AllowProfilingMarkers) noexcept : MaxCompatibleLane{ MaxCompatibility }, Execution{ ExecutionHint }, DeferredCommandBuffer{}, DeferredCommandBufferSize{0}, CommandCount{0}, IsImmediateExecution{ImmediateExecution}, IsRecordingCommands{false}, ProfilingMarkers{AllowProfilingMarkers}
{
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
			LOG_WARN(COMMAND_LIST_LOGGER, "Closed empty command list {}.", GetDebugName());
		}
		else
		{
			// If not immediately executed (in which case all commands are already executed), translates all commands
			TranslateDeferredCommands();
		}
	}

	ASSERT_EQUAL(DeferredCommandBufferSize, 0);
	ASSERT_EQUAL(GetCommandCount(), 0);
	ASSERT(DeferredCommandBuffer.empty());

	IsRecordingCommands = false;
	OnClose();
}

Earendil::Result<SyncPoint, std::string> ICommandList::EmplaceNewGPUSyncPoint()
{
	SyncPoint sync_point{ GetNextGPUSyncPoint() };
	Earendil::EmptyResult<std::string> result{ EmplaceCommand<Commands::CommandGPUSyncPoint>(sync_point, Commands::CommandGPUSyncPoint::SyncType::SIGNAL) };
	if (result.IsError())
	{
		return Earendil::Error(result.ErrorValue());
	}
	return Earendil::Valid(sync_point);
}

Earendil::EmptyResult<std::string> ICommandList::EmplaceGPUSyncPoint(SyncPoint Sync)
{
	using namespace std::string_literals;
	if (Sync.Fence.expired())
	{
		return Earendil::Error("Fence object is no longer available."s);
	}

	// TODO : check if not already reached
	Earendil::EmptyResult<std::string> result{ EmplaceCommand<Commands::CommandGPUSyncPoint>(Sync, Commands::CommandGPUSyncPoint::SyncType::SIGNAL) };
	if (result.IsError())
	{
		return Earendil::Error(result.ErrorValue());
	}
	return {};
}


Earendil::EmptyResult<std::string> ICommandList::WaitGPUSyncPoint(SyncPoint Sync)
{
	using namespace std::string_literals;
	if (Sync.Fence.expired())
	{
		return Earendil::Error("Fence object is no longer available."s);
	}

	// TODO : check if not already reached

	Earendil::EmptyResult<std::string> result{ EmplaceCommand<Commands::CommandGPUSyncPoint>(Sync, Commands::CommandGPUSyncPoint::SyncType::WAIT) };
	if (result.IsError())
	{
		return Earendil::Error(result.ErrorValue());
	}
	return {};
}

Earendil::EmptyResult<std::string> ICommandList::BeginGPUEvent(const std::string& EventName)
{
	if (!AllowsProfilingMarkers())
	{
		return {};
	}

	// Doesn't add a debug name to the command, saves on memory
	return EmplaceCommandInternal<Commands::CommandProfilingEventMarker>({}, std::to_underlying(CommandPacketFlags::NONE), EventName, Commands::ProfilingEventType::BEGIN_EVENT);
}

Earendil::EmptyResult<std::string> ICommandList::EndGPUEvent(const std::string& EventName)
{
	if (!AllowsProfilingMarkers())
	{
		return {};
	}

	// Doesn't add a debug name to the command, saves on memory
	return EmplaceCommandInternal<Commands::CommandProfilingEventMarker>({}, std::to_underlying(CommandPacketFlags::NONE), EventName, Commands::ProfilingEventType::END_EVENT);
}

Earendil::EmptyResult<std::string> ICommandList::AddEventMarker(const std::string& EventName)
{
	if (!AllowsProfilingMarkers())
	{
		return {};
	}

	// Doesn't add a debug name to the command, saves on memory
	return EmplaceCommandInternal<Commands::CommandProfilingEventMarker>({}, std::to_underlying(CommandPacketFlags::NONE), EventName, Commands::ProfilingEventType::MARKER);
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
		// CommandProfilingEventMarker is always supported
		if (TypeID != Earendil::Graphics::Commands::CommandProfilingEventMarker::TypeID)
		{
			ASSERT_DEBUG(self->SupportsCommandTypeImpl(TypeID));
		}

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
