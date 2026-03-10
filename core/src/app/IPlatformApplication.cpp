#include <app/IPlatformApplication.h>

#include <app/CommandLine.h> // CommandLine
#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT_EQUAL

using namespace Earendil::App;
using namespace Earendil::Graphics;

IPlatformApplication::IPlatformApplication(const CommandLine& CommandLineArguments) : CommandLineArguments{CommandLineArguments}, PluginManager{}
{
}
