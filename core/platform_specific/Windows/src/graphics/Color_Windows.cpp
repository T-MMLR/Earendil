#include <graphics/Color_Windows.h>

#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT
#include <common/Utils_Windows.h> // WCharStrToString

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif // NOMINMAX

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Devices.Display.Core.h>
#include <winrt/Windows.Graphics.DirectX.h>
#include <windows.devices.display.core.interop.h>
#include <wrl.h> // ComPtr
#include <winuser.h> // GetDisplayConfigBufferSizes, QueryDisplayConfig, DisplayConfigGetDeviceInfo, GetMonitorInfoW

#include <Windows.Graphics.Display.Interop.h> // IDisplayInformationStaticsInterop
#include <winrt/Windows.Graphics.Display.h>

#include <vector> // std::vector
#include <format> // std::format

using namespace winrt::Windows::Graphics::Display;

using namespace winrt::Windows::Graphics::Display;
using namespace winrt::Windows::Devices::Display::Core;
using Microsoft::WRL::ComPtr;

using namespace Earendil::Graphics;

DisplayInformation Earendil::Windows::GetDisplayInformation(::HWND window)
{
	ASSERT_N_EQUAL(window, nullptr);
	/*
	// This works for a window created win CoreWindow (UWP/WinRT)
	// Not usable for win32, see : https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/desktop-to-uwp-supported-api

	auto factory{ winrt::get_activation_factory<DisplayInformation>() };
	// Query the statics interface
	IDisplayInformationStatics statics{ factory.as<IDisplayInformationStatics>() };
	return statics.GetForCurrentView();
	*/

	auto factory{ winrt::get_activation_factory<DisplayInformation,
		IDisplayInformationStaticsInterop>() };

	// GetAdvancedColorInfo was added in Windows 10 version 1803 (SDK 17134)
	// TODO : add test for this and don't define function
	DisplayInformation display_info{ nullptr };

	winrt::check_hresult(
		factory->GetForWindow(
			window,
			winrt::guid_of<DisplayInformation>(),
			winrt::put_abi(display_info)
		)
	);

	return display_info;
}

DisplayInformation Earendil::Windows::GetDisplayInformation(::HMONITOR monitor)
{
	ASSERT_N_EQUAL(monitor, nullptr);

	auto factory{ winrt::get_activation_factory<DisplayInformation,
		IDisplayInformationStaticsInterop>() };

	// GetAdvancedColorInfo was added in Windows 10 version 1803 (SDK 17134)
	// TODO : add test for this and don't define function
	DisplayInformation display_info{ nullptr };

	winrt::check_hresult(
		factory->GetForMonitor(
			monitor,
			winrt::guid_of<DisplayInformation>(),
			winrt::put_abi(display_info)
		)
	);

	return display_info;
}

DisplayInformation Earendil::Windows::GetDisplayInformation(Earendil::Graphics::MonitorHandle Monitor)
{
	ASSERT_N_EQUAL(Monitor, nullptr);
	return GetDisplayInformation(static_cast<::HMONITOR>(Monitor));
}

Earendil::Windows::WindowsDisplayColorFeatures Earendil::Windows::GetDisplayColorFeatures(Earendil::Graphics::MonitorHandle Monitor)
{
	const DisplayInformation display_information{ GetDisplayInformation(Monitor) };
	const AdvancedColorInfo advanced_color_info{ display_information.GetAdvancedColorInfo() };
	const AdvancedColorKind current_enabled_advanced_color{ advanced_color_info.CurrentAdvancedColorKind() };

	const auto get_feature_support = [&advanced_color_info, current_enabled_advanced_color](AdvancedColorKind kind) -> WindowsColorFeatureSupport
		{
			// Feature is available (supported) but might be disabled
			const bool feature_available{ advanced_color_info.IsAdvancedColorKindAvailable(kind) };
			if (!feature_available)
			{
				return WindowsColorFeatureSupport::NOT_SUPPORTED;
			}

			return current_enabled_advanced_color == kind ? WindowsColorFeatureSupport::ENABLED : WindowsColorFeatureSupport::SUPPORTED_DISABLED_OS;
		};

	return WindowsDisplayColorFeatures{
		.HDR = get_feature_support(AdvancedColorKind::HighDynamicRange),
		.WCG = get_feature_support(AdvancedColorKind::WideColorGamut),
	};
}

std::vector<::DISPLAYCONFIG_PATH_INFO> Earendil::Windows::GetTargetDisplayPaths(MonitorHandle Monitor)
{
	ASSERT_N_EQUAL(Monitor, nullptr);
	return GetTargetDisplayPaths(static_cast<::HMONITOR>(Monitor));
}

std::vector<::DISPLAYCONFIG_PATH_INFO> Earendil::Windows::GetTargetDisplayPaths(::HMONITOR Monitor)
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	::MONITORINFOEXW mi{};
	mi.cbSize = sizeof(mi);

	if (::GetMonitorInfoW(Monitor, &mi)) {
		// ::MONITORINFOEXW::szDevice matches DXGI_OUTPUT_DESC1::DeviceName
		// mi.szDevice contains display name, like "\\.\DISPLAY1"
		// Will be matched agains ::DISPLAYCONFIG_SOURCE_DEVICE_NAME::viewGdiDeviceName
		std::string monitor_name{ Earendil::Windows::WCharStrToString(mi.szDevice) };
		return Earendil::Windows::GetTargetDisplayPaths(monitor_name);
	}

	// TODO : log error "Could not get monitor info."
	return {};
}

std::vector<::DISPLAYCONFIG_PATH_INFO> Earendil::Windows::GetTargetDisplayPaths(const std::string& DisplayName)
{
	// Queries Windows display topology, supported flags :
	// QDC_ALL_PATHS : all possible combinations of display <-> targets paths, including inactive ones (most expensive flag)
	// QDC_ONLY_ACTIVE_PATHS : only active displays 
	// QDC_DATABASE_CURRENT : active paths, as stored in the persistent CCD (Connecting and Configuring Displays) database
	// ^ These three flags should be mutually exclusive (or else ERROR_INVALID_PARAMETER will be returned)
	// The following extra flags can also be toggled :
	// QDC_VIRTUAL_MODE_AWARE : Windows 10+, support for virtual display modes (different than monitor hardware resolution, because of OS settings like DPI scaling, remote displays, internal composition modes...). Using this flag, the DISPLAYCONFIG_PATH_INFO may contain information about the virtual mode and not the actual monitor EDID properties.
	// QDC_INCLUDE_HMD : include HMD in the active paths (only for QDC_ONLY_ACTIVE_PATHS)
	// QDC_VIRTUAL_REFRESH_RATE_AWARE : Windows 11+, support for virtual refresh rate, makes the application see the virtual refresh rate instead of the monitor EDID information (VRR/FreeSync/G-Sync, Dynamic Refresh Rate power modes)
	// See documentation : https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-querydisplayconfig
	const ::UINT32 flags{ QDC_ONLY_ACTIVE_PATHS };

	::LONG result{ 0 };
	std::vector<::DISPLAYCONFIG_PATH_INFO> paths{};
	std::vector<::DISPLAYCONFIG_MODE_INFO> modes{};

	// Between the call to GetDisplayConfigBufferSizes and QueryDisplayConfig, the display topology (and num_paths or num_modes) could change.
	// Calling in a loop ensures that the results are coherent.
	do {
		// Number of DISPLAYCONFIG_PATH_INFO entries to allocate
		::UINT num_paths{ 0u };
		// Number of DISPLAYCONFIG_MODE_INFO entries to allocate
		::UINT num_modes{ 0u };

		result = ::GetDisplayConfigBufferSizes(flags, &num_paths, &num_modes);
		if (result == ERROR_SUCCESS) {
			paths.resize(num_paths);
			modes.resize(num_modes);
			result = ::QueryDisplayConfig(flags, &num_paths, paths.data(), &num_modes, modes.data(), nullptr);
		}
	} while (result == ERROR_INSUFFICIENT_BUFFER);

	if (result != ERROR_SUCCESS)
	{
		// TODO : log error "Could not get display config buffers."
		return {};
	}

	std::vector<DISPLAYCONFIG_PATH_INFO> matching_paths{};
	matching_paths.reserve(paths.size());

	// https://github.com/Aleksoid1978/VideoRenderer/blob/master/Source/DisplayConfig.cpp
	// https://github.com/Codectory/AutoActions/blob/main/Source/HDRController/HDRController/HDRController.cpp

	for (const ::DISPLAYCONFIG_PATH_INFO& path : paths)
	{
		// Windows logical desktop display path (like \\.\DISPLAY1)
		// The output image from the GPU (often called graphics adapter)
		::DISPLAYCONFIG_SOURCE_DEVICE_NAME source = {
			.header = { DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME, sizeof(source), path.sourceInfo.adapterId, path.sourceInfo.id },
			.viewGdiDeviceName = {},
		};

		// Hardware physical monitor info
		// Connected to the computer using cables (HDMI, DisplayPort, USB-C) or remote desktop
		::DISPLAYCONFIG_TARGET_DEVICE_NAME target = {
			.header = { DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME, sizeof(target), path.targetInfo.adapterId, path.targetInfo.id },
		};

		// The source display gets routed to one or several targets (physical output).
		// The paths encode that routing information.
		// One source -> multiple targets = duplication/mirroring

		if (::DisplayConfigGetDeviceInfo(&source.header) != ERROR_SUCCESS)
		{
			continue;
		}

		if (::DisplayConfigGetDeviceInfo(&target.header) != ERROR_SUCCESS)
		{
			continue;
		}

		// target.monitorDevicePath is a complex path like \\?\DISPLAY#HWP3279#5&464316f&0&UID135429#{e6f07b5f-ee97-4a90-b076-33f57bf4eaa7}
		// target.monitorFriendlyDeviceName is a user friendly name like HP E232
		// source.viewGdiDeviceName is the display root path name like \\.\DISPLAY3 <- We will be using that
		const std::string target_display_name{ Earendil::Windows::WCharStrToString(source.viewGdiDeviceName) };
		// Alternatively use a string comparison function like _wcsicmp and check if != 0
		if (DisplayName != target_display_name)
		{
			continue;
		}

		// Display found
		matching_paths.push_back(path);
	}

	if (matching_paths.empty())
	{
		// TODO : log error std::format("Could not find display with name : '{}'.", DisplayName)
	}

	return matching_paths;
}

Earendil::Result<float, std::string> Earendil::Windows::GetDisplayWhiteLevelLuminanceNits(MonitorHandle Monitor)
{
	ASSERT_N_EQUAL(Monitor, nullptr);
	return GetDisplayWhiteLevelLuminanceNits(static_cast<::HMONITOR>(Monitor));
}

Earendil::Result<float, std::string> Earendil::Windows::GetDisplayWhiteLevelLuminanceNits(::HMONITOR Monitor)
{
	ASSERT_N_EQUAL(Monitor, nullptr);
	
	::MONITORINFOEXW mi{};
	mi.cbSize = sizeof(mi);

	if (::GetMonitorInfoW(Monitor, &mi)) {
		// ::MONITORINFOEXW::szDevice matches DXGI_OUTPUT_DESC1::DeviceName
		// mi.szDevice contains display name, like "\\.\DISPLAY1"
		// Will be matched agains ::DISPLAYCONFIG_SOURCE_DEVICE_NAME::viewGdiDeviceName
		std::string monitor_name{ Earendil::Windows::WCharStrToString(mi.szDevice) };
		return Earendil::Windows::GetDisplayWhiteLevelLuminanceNits(monitor_name);
	}

	return Earendil::Error<std::string>("Could not get monitor info.");
}

Earendil::Result<float, std::string> Earendil::Windows::GetDisplayWhiteLevelLuminanceNits(const std::string& DisplayName)
{
	const std::vector<::DISPLAYCONFIG_PATH_INFO> paths{ Earendil::Windows::GetTargetDisplayPaths(DisplayName) };
	if (paths.empty())
	{
		return Earendil::Error<std::string>(std::format("Could not find display with name : '{}'.", DisplayName));
	}

	return GetDisplayWhiteLevelLuminanceNits(paths[0]);
}

Earendil::Result<float, std::string> Earendil::Windows::GetDisplayWhiteLevelLuminanceNits(const ::DISPLAYCONFIG_PATH_INFO& DisplayPath)
{
	::DISPLAYCONFIG_SDR_WHITE_LEVEL white_level{};
	white_level.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SDR_WHITE_LEVEL;
	white_level.header.size = sizeof(white_level);
	white_level.header.adapterId = DisplayPath.targetInfo.adapterId;
	white_level.header.id = DisplayPath.targetInfo.id;
	if (DisplayConfigGetDeviceInfo(&white_level.header) == ERROR_SUCCESS)
	{
		// ::DISPLAYCONFIG_SDR_WHITE_LEVEL::SDRWhiteLevel is a factor (in thousandths of nits, relative to the common SDR white luminance level 80 nits)
		return Earendil::Valid<float>((white_level.SDRWhiteLevel / 1000.0f) * 80.0f);
	}
	else
	{
		return Earendil::Error<std::string>(std::format("Error while getting display config info for SDR white level : '{}'.", Earendil::Windows::GetLastErrorCodeString()));
	}
}


Earendil::Result<DisplayColorProperties, std::string> Earendil::Windows::GetDisplayColorProperties(MonitorHandle Monitor)
{
	ASSERT_N_EQUAL(Monitor, nullptr);
	return GetDisplayColorProperties(static_cast<::HMONITOR>(Monitor));
}

Earendil::Result<DisplayColorProperties, std::string> Earendil::Windows::GetDisplayColorProperties(::HMONITOR Monitor)
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	::MONITORINFOEXW mi{};
	mi.cbSize = sizeof(mi);

	if (::GetMonitorInfoW(Monitor, &mi)) {
		// ::MONITORINFOEXW::szDevice matches DXGI_OUTPUT_DESC1::DeviceName
		// mi.szDevice contains display name, like "\\.\DISPLAY1"
		// Will be matched agains ::DISPLAYCONFIG_SOURCE_DEVICE_NAME::viewGdiDeviceName
		std::string monitor_name{ Earendil::Windows::WCharStrToString(mi.szDevice) };
		return Earendil::Windows::GetDisplayColorProperties(monitor_name);
	}

	return Earendil::Error<std::string>("Could not get monitor info.");
}

Earendil::Result<DisplayColorProperties, std::string> Earendil::Windows::GetDisplayColorProperties(const std::string& DisplayName)
{
	const std::vector<::DISPLAYCONFIG_PATH_INFO> paths{ Earendil::Windows::GetTargetDisplayPaths(DisplayName) };
	if (paths.empty())
	{
		return Earendil::Error<std::string>(std::format("Could not find display with name : '{}'.", DisplayName));
	}

	return GetDisplayColorProperties(paths[0]);
}

Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> Earendil::Windows::GetDisplayColorProperties(const ::DISPLAYCONFIG_PATH_INFO& DisplayPath)
{
	Earendil::Result<float, std::string> white_level_result{ GetDisplayWhiteLevelLuminanceNits(DisplayPath) };
	if (white_level_result.IsError())
	{
		return Earendil::Error<std::string>(std::move(white_level_result.ErrorValue()));
	}

	// Use DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO_2 first, and if DisplayConfigGetDeviceInfo fails, use V1
	// Was added in Windows SDK build >= 26100 (Windows 11), the macro DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO_2 is available in  wingdi.h
	// On my computer, I don't have this SDK version, but here is a copy of 26100 wingdi.h : https://github.com/xbmc/xbmc/blob/0acc159626054cdc66d452a5e8df0df74e87ba0b/xbmc/platform/win32/SDK_26100.h#L48
	// Usage examples : https://github.com/SpecialKO/SpecialK/blob/a69d3a0d3a751decb065715bf3a95317de60c7df/src/render/render_backend.cpp#L5419
	// https://github.com/Filoppi/Luma-Framework/blob/d626a59d80f66f8c02e787cd038c702529877054/Source/Core/utils/display.hpp#L750
	// https://github.com/7gxycn08/PyAutoActions/blob/51fed9c8257cc131a95b52c7c526b37d36c7c779/HDRSwitch/HDRSwitch.cpp#L263
#if defined(DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO_2)
	::DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO_2 ac_info_2{};
	// The header is the same in v1 and v2
	ac_info_2.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO_2;
	ac_info_2.header.size = sizeof(ac_info_2);
	ac_info_2.header.adapterId = DisplayPath.targetInfo.adapterId;
	ac_info_2.header.id = DisplayPath.targetInfo.id;

	if (DisplayConfigGetDeviceInfo(&acInfo.header) == ERROR_SUCCESS)
	{
		// TODO : update logic for V2 API
		const bool hdr_supported{ acInfo.advancedColorSupported && acInfo.highDynamicRangeSupported && !acInfo.advancedColorLimitedByPolicy };
		const bool hdr_enabled{ hdr_supported && acInfo.advancedColorActive && acInfo.highDynamicRangeUserEnabled && acInfo.activeColorMode == DISPLAYCONFIG_ADVANCED_COLOR_MODE_HDR };
		const bool wide_gamut{ acInfo.advancedColorSupported && acInfo.wideColorUserEnabled && !acInfo.advancedColorLimitedByPolicy && acInfo.activeColorMode == DISPLAYCONFIG_ADVANCED_COLOR_MODE_WCG };
		const DISPLAYCONFIG_COLOR_ENCODING color_encoding{ acInfo.colorEncoding };

		DisplayColorProperties display_properties
		{
			.DisplayKnownColorSpace = color_encoding == DISPLAYCONFIG_COLOR_ENCODING::DISPLAYCONFIG_COLOR_ENCODING_RGB ? ColorSpace::SRGB : ColorSpace::YCBCR,
			.BitsPerChannel = acInfo.bitsPerColorChannel,
			.WhiteLevelLuminanceNits = white_level_result.ValidValue(),
			.HighDynamicRangeEnabled = hdr_enabled,
			.WideColorGamutEnabled = wide_gamut
			// The rest stays at std::nullopt
		};

		return Earendil::Valid<DisplayColorProperties>(display_properties);
	}
	else
	{
		return Earendil::Error<std::string>(std::format("Error while getting display config info, using V2 API : '{}'.", Earendil::Windows::GetLastErrorCodeString()));
	}
#endif

	::DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO acInfo{};
	acInfo.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO;
	acInfo.header.size = sizeof(acInfo);
	acInfo.header.adapterId = DisplayPath.targetInfo.adapterId;
	acInfo.header.id = DisplayPath.targetInfo.id;

	if (DisplayConfigGetDeviceInfo(&acInfo.header) == ERROR_SUCCESS)
	{
		// Is the monitor capable of HDR or WCG
		const bool hdr_supported{ static_cast<bool>(acInfo.advancedColorSupported) };
		// Is the OS currently running in HDR or WCG on that monitor
		const bool hdr_enabled{ static_cast<bool>(acInfo.advancedColorEnabled) };
		if (hdr_enabled)
		{
			ASSERT(hdr_supported);
		}
		const bool wide_gamut{ static_cast<bool>(acInfo.wideColorEnforced) };
		const DISPLAYCONFIG_COLOR_ENCODING color_encoding{ acInfo.colorEncoding };

		DisplayColorProperties display_properties
		{
			.DisplayKnownColorSpace = color_encoding == DISPLAYCONFIG_COLOR_ENCODING::DISPLAYCONFIG_COLOR_ENCODING_RGB ? ColorSpace::SRGB : ColorSpace::YCBCR,
			.BitsPerChannel = acInfo.bitsPerColorChannel,
			.HDRMode = hdr_enabled ? HDRStandard::ANY_HDR : HDRStandard::SDR,
			.WhiteLevelLuminanceNits = white_level_result.ValidValue(),
			// .WideColorGamutEnabled = wide_gamut
			// The rest stays at std::nullopt
		};

		return Earendil::Valid<DisplayColorProperties>(display_properties);

	}
	else
	{
		return Earendil::Error<std::string>(std::format("Error while getting display config info : '{}'.", Earendil::Windows::GetLastErrorCodeString()));
	}
}

Earendil::EmptyResult<std::string> Earendil::Windows::SetDisplayInformation(Earendil::Graphics::MonitorHandle Monitor, const DisplayColorProperties& Properties)
{
	// DISPLAYCONFIG_MODE_INFO 
	/*if (IsRuntimeVersionGreaterOrEqual(Versions::WIN_11_24H2))
	{
		::DISPLAYCONFIG_SET_HDR_STATE set_hdr{
		.header = { DISPLAYCONFIG_DEVICE_INFO_SET_HDR_STATE, sizeof(set_hdr);
		setHdrState.header.adapterId = identifier.adapterId;
		setHdrState.header.id = identifier.id;
		setHdrState.enableHdr = enabled ? TRUE : FALSE;
		}

		result = DisplayConfigSetDeviceInfo(&setHdrState.header);
	}
	else // older than Windows 11 24H2
	{
		DISPLAYCONFIG_SET_ADVANCED_COLOR_STATE setColorState = {};
		setColorState.header.type = DISPLAYCONFIG_DEVICE_INFO_SET_ADVANCED_COLOR_STATE;
		setColorState.header.size = sizeof(setColorState);
		setColorState.header.adapterId = identifier.adapterId;
		setColorState.header.id = identifier.id;
		setColorState.enableAdvancedColor = enabled ? TRUE : FALSE;

		result = DisplayConfigSetDeviceInfo(&setColorState.header);
	}*/
	return {};
}

bool Earendil::Windows::IsHDRStandardAllowedOnWindows(HDRStandard HDRMode)
{
	/*switch (HDRMode)
	{
	case HDRStandard::SDR:
	case HDRStandard::HDR10:
	case HDRStandard::HDR10_RAW_PASSTHROUGH:
	case HDRStandard::HDR10_PLUS_GAMING:
	case HDRStandard::DOLBY_VISION:
	case HDRStandard::FREESYNC_HDR:
		return true;
	default:
		return false;
	}*/

	for (HDRStandard supported : Earendil::Windows::WINDOWS_SUPPORTED_HDR_STANDARDS)
	{
		if (supported == HDRMode)
		{
			return true;
		}
	}

	return false;
}

Earendil::Result<Earendil::Graphics::HDRStandardMonitorSupport, std::string> Earendil::Windows::GetAnyHDRSupportOnWindows(MonitorHandle Monitor)
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	// Query whether Windows allows HDR (any standard) at OS level
	Earendil::Result<DisplayColorProperties, std::string> result_windows{ Earendil::Windows::GetDisplayColorProperties(Monitor) };
	if (result_windows.IsError())
	{
		return Earendil::Error<std::string>(result_windows.ErrorValue());
	}

	// Windows will only return ANY_HDR or SDR, no specific HDRStandard, only check if HDRMode is HDR
	const DisplayColorProperties color_properties_windows{ result_windows.ValidValue() };
	if (color_properties_windows.HDRMode.has_value() && !IsHDRStandardHDR(color_properties_windows.HDRMode.value()))
	{
		return Earendil::Valid<HDRStandardMonitorSupport>(HDRStandardMonitorSupport::UNSUPPORTED_DISABLED_BY_OS);
	}
	else if (!color_properties_windows.HDRMode.has_value())
	{
		return Earendil::Error<std::string>("Windows GetDisplayColorProperties returned an empty HDRMode field in DisplayColorProperties. Ignoring HDR support query for Windows and assuming supported.");
	}

	return Earendil::Valid<HDRStandardMonitorSupport>(HDRStandardMonitorSupport::SUPPORTED);
}