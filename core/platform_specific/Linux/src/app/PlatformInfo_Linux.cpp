#include <app/PlatformInfo.h>

std::optional<KnownPlatform> Earendil::App::PlatformGetKnownPlatform()
{
	return KnownPlatform::LINUX;
}

std::string Earendil::App::PlatformGetOSDescription()
{
	return "Linux";
}