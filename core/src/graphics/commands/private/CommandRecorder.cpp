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

void CommandRecorder::Reset()
{
	ForEachCommand([](CommandHeader& Header, std::span<std::byte> PacketData, std::string_view OptionalDebugName, void *UserData) {
		if (Header.Destructor)
		{
			Header.Destructor(PacketData.data());
		}
	}, nullptr);

	Allocator.Reset(true);
	CommandCount = 0;
	FirstCommand = std::nullopt;
	LastEmplacedCommand = nullptr;
}
