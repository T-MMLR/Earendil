#include <graphics/commands/private/CommandRecorder.h>

using namespace Earendil::Graphics;

CommandRecorder::~CommandRecorder() noexcept
{
	Reset();
}

bool CommandRecorder::HasAnyCommand() const
{
	ASSERT_EQUAL(CommandCount > 0, FirstCommand.has_value());
	ASSERT_EQUAL(CommandCount > 0, LastEmplacedCommand != nullptr);
	return CommandCount > 0;
}

std::size_t CommandRecorder::GetCommandCount() const
{
	return CommandCount;
}

void CommandRecorder::Reset()
{
	ForEachCommand([](CommandHeader& Header, std::span<std::byte> PacketData, std::string_view OptionalDebugName, void *UserData) {
		if (Header.Destructor)
		{
			Header.Destructor(PacketData.data());
		}
		else
		{
			// Call virtual destructor manually, this is a fallback that should be removed in the future
			ICommandPacket* base{ reinterpret_cast<ICommandPacket*>(PacketData.data()) };
			base->~ICommandPacket();
		}
	}, nullptr);

	Allocator.Reset(true);
	CommandCount = 0;
	FirstCommand = std::nullopt;
	LastEmplacedCommand = nullptr;
}

const Earendil::ArenaAllocator& CommandRecorder::GetUnderlyingAllocator() const
{
	return Allocator;
}
