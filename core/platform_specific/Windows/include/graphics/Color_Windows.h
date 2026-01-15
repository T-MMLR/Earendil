#pragma once

#ifndef EARENDIL_COMMON_COLOR_WINDOWS_H
#define EARENDIL_COMMON_COLOR_WINDOWS_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <winrt/windows.graphics.display.h> // DisplayInformation, AdvancedColorInfo

namespace Earendil::Windows
{
	[[nodiscard]] winrt::Windows::Graphics::Display::DisplayInformation GetDisplayInformation();
	[[nodiscard]] winrt::Windows::Graphics::Display::AdvancedColorInfo GetAdvancedColorInfo();
}

#endif // EARENDIL_COMMON_COLOR_WINDOWS_H