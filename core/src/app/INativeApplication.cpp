#include <app/INativeApplication.h>

#include <app/CommandLine.h> // CommandLine

Earendil::App::INativeApplication::INativeApplication(const CommandLine& CommandLineArguments) : CommandLineArguments{CommandLineArguments}, PluginManager{}
{
}
