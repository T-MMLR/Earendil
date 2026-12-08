#include <graphics/commands/ICommandList.h>

#include <common/Logger.h> // LOG_WARN, LOG_ERROR_BREAK
#include <graphics/GraphicsProfiler.h> // GraphicsProfiler
#include <graphics/commands/core/CommandResourceDependency.h> // CommandResourceDependency

#include <utility> // std::move

using namespace Earendil::Graphics;

ICommandList::ICommandList(bool ImmediateExecution, bool AllowProfilingMarkers, std::underlying_type_t<ExecutionDomain> OptionalDomainRestriction/* = std::to_underlying(ExecutionDomain::NONE)*/) noexcept : IsImmediateExecution{ ImmediateExecution }, ExecutionRestriction{ OptionalDomainRestriction }, Recorder{}, CurrentState{ CommandListState::CREATED }, ProfilingMarkers{ AllowProfilingMarkers }
{
	// If domain restriction mask is ExecutionDomain::NONE, it will disallow all commands, which is not a valid usage
	ASSERT(FlagsCount<ExecutionDomain>(OptionalDomainRestriction) > 0);
}

void ICommandList::Begin()
{
	// Calling Begin while the command list is already recording is invalid
	ASSERT(!IsRecording());
	ASSERT(CurrentState == CommandListState::CREATED);
	// Calling Begin while the command list still has commands that haven't been executed or flushed is invalid
	ASSERT(GetCommandCount() == 0);

	CurrentState = CommandListState::RECORDING;
	EmplacedExecutionDomains = ExecutionRestriction; // ALL when unrestricted
	ImmediateCommandsCount = 0;
	TranslatedCommandsCount = 0;
	BeginImpl();
}

void ICommandList::Close()
{
	// Calling Close while the command list is already closed is invalid
	ASSERT(IsRecording());
	ASSERT(CurrentState == CommandListState::RECORDING);

	// Check that recorded commands execution domains respects the restriction
	if (HasExecutionDomainRestrictions())
	{
		ASSERT_EQUAL((GetRecordedExecutionDomains() & ExecutionRestriction), GetRecordedExecutionDomains());
	}

	PreCloseImpl();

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

	CurrentState = CommandListState::CLOSED;
	PostCloseImpl();
}

Earendil::EmptyResult<std::string> ICommandList::EmplaceResourceDependency(const Dependency& ResourceDependency)
{
	using namespace Commands::Core;

	// Perform validation here

	return EmplaceCommandInternal<CommandResourceDependency>({}, std::to_underlying(CommandPacketFlags::NONE), ResourceDependency);
}

Earendil::Result<Dependency, std::string> ICommandList::BeginSplitResourceDependency(const Dependency& ResourceDependency)
{
	// Convert from FULL to SPLIT_BEGIN_RELEASE split dependency
	Dependency begin_dependency{ ResourceDependency.ToBeginSplitDependency() };

	if (Earendil::EmptyResult<std::string> res{ EmplaceResourceDependency(begin_dependency) }; res.IsError())
	{
		return Earendil::Error<std::string>(res.ErrorValue());
	}

	// Convert SPLIT_BEGIN_RELEASE to SPLIT_END_ACQUIRE split dependency
	return Earendil::Valid<Dependency>(std::move(begin_dependency).ToEndSplitDependency());
}

bool ICommandList::IsImmediate() const
{
	return IsImmediateExecution;
}

bool ICommandList::IsRecording() const
{
	return CurrentState == CommandListState::RECORDING;
}

bool ICommandList::IsClosed() const
{
	return CurrentState == CommandListState::CLOSED;
}

std::size_t ICommandList::GetCommandCount() const
{
	return IsImmediate() ? ImmediateCommandsCount : (CurrentState != CommandListState::CLOSED ? Recorder.GetCommandCount() : TranslatedCommandsCount);
}

std::size_t ICommandList::GetSizeInBytes() const
{
	if (IsImmediate())
	{
		return 0;
	}

	return Recorder.GetUnderlyingAllocator().GetTotalAllocatedBytes();;
}

bool ICommandList::AllowsProfilingMarkers() const
{
	return ProfilingMarkers;
}

bool ICommandList::HasExecutionDomainRestrictions() const
{
	return ExecutionRestriction != std::to_underlying(ExecutionDomain::ALL);
}

std::underlying_type_t<ExecutionDomain> ICommandList::GetAllowedExecutionDomains() const
{
	ASSERT_EQUAL(ExecutionRestriction & EmplacedExecutionDomains, EmplacedExecutionDomains);
	return ExecutionRestriction;
}

std::underlying_type_t<ExecutionDomain> ICommandList::GetRecordedExecutionDomains() const
{
	if (GetCommandCount() > 0)
	{
		ASSERT_EQUAL(ExecutionRestriction & EmplacedExecutionDomains, EmplacedExecutionDomains);
		return EmplacedExecutionDomains;
	}
	else
	{
		// It is easier for the initial value of EmplacedExecutionDomains to be ALL, but that wouldn't make any sense to return it now
		return std::to_underlying(ExecutionDomain::NONE);
	}
}

void ICommandList::ExecuteCoreCommandPacket(Earendil::Graphics::CommandID ID, std::span<const std::byte> PacketData)
{
	ASSERT(IsCoreCommandID(ID));
	ASSERT(!PacketData.empty());
	ASSERT_N_EQUAL(PacketData.data(), nullptr);

	using namespace Commands::Core;

	switch (ID)
	{
	case CommandProfilingEventMarker::TypeID:
	{
		if (PacketData.size() < sizeof(CommandProfilingEventMarker))
		{
			LOG_ERROR_BREAK(COMMAND_LIST_LOGGER, "Found packet data with size {}b (instead of {}b) while executing command packet of type {}.", PacketData.size(), sizeof(CommandProfilingEventMarker), ID);
			return;
		}

		const CommandProfilingEventMarker *const command{ reinterpret_cast<const CommandProfilingEventMarker*>(PacketData.data()) };
		ExecuteCommandProfilingEventMarker(*command);
		return;
	}
	// Add other commands here
	default:
		UNREACHEABLE();
		LOG_ERROR_BREAK(COMMAND_LIST_LOGGER, "Unsupported Core command ID found.");
		return;
	}
}

void ICommandList::ExecuteCommandProfilingEventMarker(const Commands::Core::CommandProfilingEventMarker& Command)
{
	if (!GraphicsProfiler::IsEnabled() || !GraphicsProfiler::IsAnyProfilerAvailable())
	{
		return;
	}

	using namespace Commands::Core;

	switch (Command.Type)
	{
	case ProfilingEventType::BEGIN_EVENT:
		GraphicsProfiler::BeginGPUEvent(*this, Command.EventName);
		break;
	case ProfilingEventType::END_EVENT:
		GraphicsProfiler::EndGPUEvent(*this, Command.EventName);
		break;
	case ProfilingEventType::MARKER:
		GraphicsProfiler::SetGPUMarker(*this, Command.EventName);
		break;
	default:
		UNREACHEABLE();
		LOG_ERROR_BREAK(COMMAND_LIST_LOGGER, "Unsupported CommandProfilingEventMarker event type.");
		return;
	}
}

void ICommandList::ExecuteCommandPacket(Earendil::Graphics::CommandID ID, std::span<const std::byte> PacketData)
{
	if (IsCoreCommandID(ID))
	{
		ExecuteCoreCommandPacket(ID, PacketData);
	}
	else
	{
		// Normally this has already been checked
		ASSERT_DEBUG(SupportsCommandTypeImpl(ID));
		ExecuteCommandPacketImpl(ID, PacketData);
	}
	
}

void ICommandList::TranslateDeferredCommands()
{
	ASSERT(!IsImmediate());
	ASSERT(IsRecording());
	ASSERT_EQUAL(TranslatedCommandsCount, 0);

	auto func = [](const CommandHeader& Header, std::span<std::byte> Packet, std::string_view OptionalDebugName, void *UserData) static {
		ASSERT_N_EQUAL(UserData, nullptr);
		ICommandList *self{ static_cast<ICommandList*>(UserData) };
		// Core commands are always supported
		if (!IsCoreCommandID(Header.TypeID))
		{
			ASSERT_DEBUG(self->SupportsCommandTypeImpl(Header.TypeID));
		}

		self->ExecuteCommandPacket(Header.TypeID, Packet);
		// Don't bother calling the destructor manually : it will be done in Recorder.Reset() below
		// ICommandPacket *base{ reinterpret_cast<ICommandPacket*>(Packet.data()) };
		// base->~ICommandPacket();
	};

	Recorder.ForEachCommand(func, this);
	TranslatedCommandsCount = Recorder.GetCommandCount();
	Recorder.Reset();
}