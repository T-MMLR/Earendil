#pragma once

#ifndef EARENDIL_GRAPHICS_COLOR_WINDOWS_H
#define EARENDIL_GRAPHICS_COLOR_WINDOWS_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Result.h> // Result, EmptyResult
#include <graphics/ColorSpace.h> // DisplayColorProperties
#include <graphics/DisplayMode.h> // MonitorHandle, HDRStandard

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif // NOMINMAX


#include <windows.h> // HWND, HMONITOR
#include <wingdi.h> // DISPLAYCONFIG_PATH_INFO
#include <winrt/windows.graphics.display.h> // DisplayInformation, AdvancedColorInfo

#include <string> // std::string
#include <vector> // std::vector
#include <array> // std::array

namespace Earendil::Windows
{
	/**
	 * @brief Constant array of supported HDR standards on Windows.
	 */
	constexpr inline const std::array<Earendil::Graphics::HDRStandard, 6> WINDOWS_SUPPORTED_HDR_STANDARDS = { 
		Earendil::Graphics::HDRStandard::SDR,
		Earendil::Graphics::HDRStandard::HDR10,
		Earendil::Graphics::HDRStandard::HDR10_RAW_PASSTHROUGH,
		Earendil::Graphics::HDRStandard::HDR10_PLUS_GAMING,
		Earendil::Graphics::HDRStandard::DOLBY_VISION,
		Earendil::Graphics::HDRStandard::FREESYNC_HDR
	};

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
	// These are deprecated since they depend on WinRT which is not wanted for this project
	[[nodiscard]] [[deprecated]] extern EARENDIL_API winrt::Windows::Graphics::Display::DisplayInformation GetDisplayInformation(::HWND Window);
	[[nodiscard]] [[deprecated]] extern EARENDIL_API winrt::Windows::Graphics::Display::DisplayInformation GetDisplayInformation(::HMONITOR Monitor);
	[[nodiscard]] [[deprecated]] extern EARENDIL_API winrt::Windows::Graphics::Display::DisplayInformation GetDisplayInformation(Earendil::Graphics::MonitorHandle Monitor);
	[[nodiscard]] [[deprecated]] extern EARENDIL_API WindowsDisplayColorFeatures GetDisplayColorFeatures(Earendil::Graphics::MonitorHandle Monitor);
	
	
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

	// HDR specific utility functions :

	/**
	 * @brief Doesn't check for actual full support, doesn't query the HDR enabled state or the GPU information.
	 * This is a very coarse test for the kind of HDR standards that are supported/implemented on Windows :
	 * - SDR
	 * - HDR10 and HDR10_RAW_PASSTHROUGH
	 * - HDR10+ Gaming (but not HDR10+)
	 * - DolbyVision (for content playback)
	 * - FreeSync HDR certification (AMD exclusive, not an actual signaling standard)
	 * 
	 * Uses WINDOWS_SUPPORTED_HDR_STANDARDS array.
	 * 
	 * @param HDRMode The HDRStandard to test.
	 * @return 
	 */
	[[nodiscard]] extern EARENDIL_API bool IsHDRStandardAllowedOnWindows(Earendil::Graphics::HDRStandard HDRMode);
	[[nodiscard]] extern EARENDIL_API Earendil::Result<Earendil::Graphics::HDRStandardMonitorSupport, std::string> GetAnyHDRSupportOnWindows(Earendil::Graphics::MonitorHandle Monitor);
}

#endif // EARENDIL_GRAPHICS_COLOR_WINDOWS_H