#pragma once

#ifndef EARENDIL_COMMON_COLOR_WINDOWS_H
#define EARENDIL_COMMON_COLOR_WINDOWS_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <winrt/windows.graphics.display.h> // DisplayInformation, AdvancedColorInfo

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN


#include <windows.h> // HWND, HMONITOR

#include <string> // std::string

namespace Earendil::Windows
{
	// WinRT querying of DisplayInformation (not through CoreWindow/UWP)
	[[nodiscard]] extern EARENDIL_API winrt::Windows::Graphics::Display::DisplayInformation GetDisplayInformation(::HWND Window);
	[[nodiscard]] extern EARENDIL_API winrt::Windows::Graphics::Display::DisplayInformation GetDisplayInformation(::HMONITOR Monitor);
	[[nodiscard]] extern EARENDIL_API void GetDisplayInformation2(::HMONITOR Monitor);
	[[nodiscard]] extern EARENDIL_API void GetDisplayInformation2(const std::string& DisplayName);
	extern EARENDIL_API void Test();
}

#endif // EARENDIL_COMMON_COLOR_WINDOWS_H