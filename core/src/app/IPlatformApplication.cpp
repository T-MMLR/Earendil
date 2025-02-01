#include <app/IPlatformApplication.h>

#include <app/CommandLine.h> // CommandLine

Earendil::App::IPlatformApplication::IPlatformApplication(const CommandLine& CommandLineArguments) : CommandLineArguments{CommandLineArguments}, PluginManager{}
{
}
