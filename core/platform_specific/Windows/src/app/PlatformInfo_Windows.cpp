#include <app/PlatformInfo.h>

#include <common/Utils_Windows.h> // WindowsVersionInfo, GetRuntimeWindowsVersion
#include <common/Logger.h>
#include <app/Application_Windows.h> // WINDOWS_LOGGER

#include <format> // std::format

using namespace Earendil::App;
using namespace Earendil::Windows;

std::optional<KnownPlatform> Earendil::App::PlatformGetKnownPlatform()
{
	return KnownPlatform::WINDOWS;
}

std::string Earendil::App::PlatformGetOSDescription()
{
	Earendil::Result<WindowsVersionInfo, std::string> info{ GetRuntimeWindowsVersion() };

	if (info.IsError())
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "{}", info.ErrorValue());
		return "<UNKNOWN>";
	}

	return std::format("Windows {}.{} SDK {}", info.ValidValue().Major, info.ValidValue().Minor, info.ValidValue().SDKBuildNumber);
}