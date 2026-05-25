#pragma once

#ifndef EARENDIL_GRAPHICS_COLOR_WINDOWS_H
#define EARENDIL_GRAPHICS_COLOR_WINDOWS_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Result.h> // Result, EmptyResult
#include <graphics/ColorSpace.h> // DisplayColorProperties
#include <graphics/DisplayMode.h> // MonitorHandle

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN


#include <windows.h> // HWND, HMONITOR
#include <wingdi.h> // DISPLAYCONFIG_PATH_INFO
#include <winrt/windows.graphics.display.h> // DisplayInformation, AdvancedColorInfo

#include <string> // std::string
#include <vector> // std::vector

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
	struct WindowsDisplayColorFeatures
	{
	public:
		// Implies WCG
		WindowsColorFeatureSupport HDR;
		WindowsColorFeatureSupport WCG;
		// TODO : maybe add WindowsColorFeatureSupport AdvancedColorManagement;
	};

	// WinRT querying of DisplayInformation (not through CoreWindow/UWP)
	[[nodiscard]] extern EARENDIL_API winrt::Windows::Graphics::Display::DisplayInformation GetDisplayInformation(::HWND Window);
	[[nodiscard]] extern EARENDIL_API winrt::Windows::Graphics::Display::DisplayInformation GetDisplayInformation(::HMONITOR Monitor);
	[[nodiscard]] extern EARENDIL_API winrt::Windows::Graphics::Display::DisplayInformation GetDisplayInformation(Earendil::Graphics::MonitorHandle Monitor);
	[[nodiscard]] extern EARENDIL_API WindowsDisplayColorFeatures GetDisplayColorFeatures(Earendil::Graphics::MonitorHandle Monitor);
	// wingdi API, display config
	[[nodiscard]] extern EARENDIL_API std::vector<::DISPLAYCONFIG_PATH_INFO> GetTargetDisplayPaths(Earendil::Graphics::MonitorHandle Monitor);
	[[nodiscard]] extern EARENDIL_API std::vector<::DISPLAYCONFIG_PATH_INFO> GetTargetDisplayPaths(::HMONITOR Monitor);
	// TODO : use std::string_view
	[[nodiscard]] extern EARENDIL_API std::vector<::DISPLAYCONFIG_PATH_INFO> GetTargetDisplayPaths(const std::string& DisplayName);
	[[nodiscard]] extern EARENDIL_API Earendil::Result<float, std::string> GetDisplayWhiteLevelLuminanceNits(Earendil::Graphics::MonitorHandle Monitor);
	[[nodiscard]] extern EARENDIL_API Earendil::Result<float, std::string> GetDisplayWhiteLevelLuminanceNits(::HMONITOR Monitor);
	[[nodiscard]] extern EARENDIL_API Earendil::Result<float, std::string> GetDisplayWhiteLevelLuminanceNits(const std::string& DisplayName);
	[[nodiscard]] extern EARENDIL_API Earendil::Result<float, std::string> GetDisplayWhiteLevelLuminanceNits(const ::DISPLAYCONFIG_PATH_INFO& DisplayPath);
	[[nodiscard]] extern EARENDIL_API Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetDisplayColorProperties(Earendil::Graphics::MonitorHandle Monitor);
	[[nodiscard]] extern EARENDIL_API Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetDisplayColorProperties(::HMONITOR Monitor);
	[[nodiscard]] extern EARENDIL_API Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetDisplayColorProperties(const std::string& DisplayName);
	[[nodiscard]] extern EARENDIL_API Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetDisplayColorProperties(const ::DISPLAYCONFIG_PATH_INFO& DisplayPath);
	[[nodiscard]] extern EARENDIL_API Earendil::EmptyResult<std::string> SetDisplayInformation(Earendil::Graphics::MonitorHandle Monitor, const Earendil::Graphics::DisplayColorProperties &Properties);
}

#endif // EARENDIL_GRAPHICS_COLOR_WINDOWS_H