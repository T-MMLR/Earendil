#include "WinPix.h"

#include <graphics/IGraphicsProfilingService.h> // IGraphicsProfilingService
#include <common/Asserts.h> // ASSERT_EQUAL, ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_INFO
#include <common/IncludeBeforeWindowsHeaders.h>
#include <common/Utils_Windows.h> // GetLastErrorCodeString

#include "WinPixGraphicsProfilingService.h" // WinPixGraphicsProfilingService

#include <windows.h>
#include <libloaderapi.h> // LoadLibrary

EARENDIL_PLUGIN_IMPLEMENTATION(WinPix)

WinPix::~WinPix() noexcept = default;

void WinPix::OnLoad() noexcept
{
	LOG_INFO(::WinPix::WIN_PIX_LOGGER, "OnLoad called. Registering WinPix graphics profiling service.");

	if (!::LoadLibraryEx("WinPixEventRuntime.dll", NULL, 0))
	{
		LOG_ERROR_BREAK(::WinPix::WIN_PIX_LOGGER, "{}", Earendil::Windows::GetLastErrorCodeString());
		return;
	}

	ASSERT_EQUAL(ServiceInstance, nullptr);
	ServiceInstance = std::make_unique<Earendil::Graphics::WinPixGraphicsProfilingService>();
}

void WinPix::OnUnload() noexcept
{
	LOG_INFO(::WinPix::WIN_PIX_LOGGER, "OnUnload called. Unregistering WinPix graphics profiling service.");
}
