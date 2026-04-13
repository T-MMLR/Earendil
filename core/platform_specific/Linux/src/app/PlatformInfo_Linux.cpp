#include <app/PlatformInfo.h>

using namespace Earendil::App;

std::optional<KnownPlatform> Earendil::App::PlatformGetKnownPlatform()
{
	return KnownPlatform::LINUX;
}

std::string Earendil::App::PlatformGetOSDescription()
{
	return "Linux";
}