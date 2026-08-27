#include "WinPix.h"

#include <graphics/IGraphicsProfilingService.h> // IGraphicsProfilingService
#include <common/Asserts.h> // ASSERT_EQUAL, ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_INFO
#include "WinPixGraphicsProfilingService.h" // WinPixGraphicsProfilingService

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif // NOMINMAX

#include <windows.h>
#include <libloaderapi.h> // LoadLibrary

EARENDIL_PLUGIN_IMPLEMENTATION(WinPix)

void WinPix::OnLoad() noexcept
{
	LOG_INFO(::WinPix::WIN_PIX_LOGGER, "OnLoad called. Registering WinPix graphics profiling service.");

	std::ignore = ::LoadLibraryEx("WinPixEventRuntime.dll", NULL, 0);

	ASSERT_EQUAL(ServiceInstance, nullptr);
	ServiceInstance = std::make_shared<Earendil::Graphics::WinPixGraphicsProfilingService>();
}

void WinPix::OnUnload() noexcept
{
	LOG_INFO(::WinPix::WIN_PIX_LOGGER, "OnUnload called. Unregistering WinPix graphics profiling service.");

	ASSERT_N_EQUAL(ServiceInstance, nullptr);
	ServiceInstance = nullptr;
}
