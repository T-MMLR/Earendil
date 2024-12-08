#include <app/IApplication.h>

#include <app/CommandLine.h> // CommandLine

Earendil::App::IApplication::IApplication(const CommandLine& CommandLineArguments) : CommandLineArguments{CommandLineArguments}, PluginManager{}
{
}
