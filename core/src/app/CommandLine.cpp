#include <app/CommandLine.h>

#include <utility> // std::move

Earendil::App::CommandLine::CommandLine(std::vector<std::string> Arguments) : Argugments{std::move(Arguments)}
{
}
