#pragma once

#ifndef EARENDIL_COMMON_COLOR_WINDOWS_H
#define EARENDIL_COMMON_COLOR_WINDOWS_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Result.h> // Result
#include <graphics/ColorSpace.h> // DisplayColorProperties
#include <graphics/DisplayMode.h> // MonitorHandle

#include <winrt/windows.graphics.display.h> // DisplayInformation, AdvancedColorInfo

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN


#include <windows.h> // HWND, HMONITOR

#include <string> // std::string

namespace Earendil::Windows
{
	enum class WindowsColorFeatureSupport
	{
		NOT_SUPPORTED,
		SUPPORTED_DISABLED_OS,
		ENABLED
	};

	/**
	 * https://learn.microsoft.com/en-us/uwp/api/windows.graphics.display.displayinformation?view=winrt-26100
	 */
	struct WindowsDisplayColorProperties
	{
	public:
		WindowsColorFeatureSupport HDR;
		WindowsColorFeatureSupport WCG;
		WindowsColorFeatureSupport AdvancedColorManagement;
		std::uint32_t BitsPerChannel;
		Earendil::Graphics::ColorModel ColorEncodingModel;
	};

	// WinRT querying of DisplayInformation (not through CoreWindow/UWP)
	[[nodiscard]] extern EARENDIL_API winrt::Windows::Graphics::Display::DisplayInformation GetDisplayInformation(::HWND Window);
	[[nodiscard]] extern EARENDIL_API winrt::Windows::Graphics::Display::DisplayInformation GetDisplayInformation(::HMONITOR Monitor);
	[[nodiscard]] extern EARENDIL_API Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetDisplayInformation2(Earendil::Graphics::MonitorHandle Monitor);
	[[nodiscard]] extern EARENDIL_API Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetDisplayInformation2(::HMONITOR Monitor);
	[[nodiscard]] extern EARENDIL_API Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetDisplayInformation2(const std::string& DisplayName);
}

#endif // EARENDIL_COMMON_COLOR_WINDOWS_H