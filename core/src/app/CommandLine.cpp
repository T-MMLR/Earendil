#include <app/CommandLine.h>

#include <common/Asserts.h> // ASSERT

#include <utility> // std::move

using namespace Earendil::App;

CommandLine::CommandLine(std::vector<std::string> Arguments) : Arguments{std::move(Arguments)}
{
}

std::size_t CommandLine::GetArgumentsCount() const
{
	return Arguments.size();
}

std::string_view CommandLine::GetArgumentAt(std::size_t Index) const
{
	ASSERT(Index < GetArgumentsCount());

	return Arguments[Index];
}
