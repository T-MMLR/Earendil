#include <app/PlatformInfo.h>

using namespace Earendil::App;

std::optional<KnownPlatform> Earendil::App::PlatformGetKnownPlatform()
{
    return KnownPlatform::MAC;
}

std::optional<PlatformArchitecture> PlatformGetKnownPlatformArchitecture()
{
    // TODO : implement proper architecture detection using CMake
    // Use : https://github.com/civetweb/civetweb/blob/master/cmake/DetermineTargetArchitecture.cmake
    return std::nullopt;
}

std::string Earendil::App::PlatformGetOSDescription()
{
    return "MacOS";
}