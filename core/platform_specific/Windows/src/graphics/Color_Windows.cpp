#include <graphics/Color_Windows.h>

#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Utils_Windows.h> // WCharStrToString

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

using namespace winrt::Windows::Graphics::Display;

using namespace winrt::Windows::Graphics::Display;
using namespace winrt::Windows::Devices::Display::Core;
using Microsoft::WRL::ComPtr;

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

void Earendil::Windows::GetDisplayInformation2(::HMONITOR Monitor)
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	::MONITORINFOEXW mi{};
	mi.cbSize = sizeof(mi);

	if (::GetMonitorInfoW(Monitor, &mi)) {
		// ::MONITORINFOEXW::szDevice matches DXGI_OUTPUT_DESC1::DeviceName
		// mi.szDevice contains display name, like "\\.\DISPLAY1"
		std::string monitor_name{ Earendil::Windows::WCharStrToString(mi.szDevice) };
		return Earendil::Windows::GetDisplayInformation2(monitor_name);
	}
	// TODO : log error could not get monitor info
	return;
}

void Earendil::Windows::GetDisplayInformation2(const std::string& DisplayName)
{
	::LONG result{ 0 };
	std::vector<::DISPLAYCONFIG_PATH_INFO> paths{};
	std::vector<::DISPLAYCONFIG_MODE_INFO> modes{};

	// Between the call to GetDisplayConfigBufferSizes and QueryDisplayConfig, the display topology (and num_paths or num_modes) could change.
	// Calling in a loop ensures that the results are coherent.
	do {
		// Number of DISPLAYCONFIG_PATH_INFO entries to allocate
		::UINT num_paths{ 0 };
		// Number of DISPLAYCONFIG_MODE_INFO entries to allocate
		::UINT num_modes{ 0 };

		// Queries Windows display topology, supported flags :
		// QDC_ALL_PATHS : all possible combinations of display <-> targets paths, including inactive ones (most expensive flag)
		// QDC_ONLY_ACTIVE_PATHS : only active displays 
		// QDC_DATABASE_CURRENT : active paths, as stored in the persistent CCD (Connecting and Configuring Displays) database
		// ^ These three flags should be mutally exclusive (or else ERROR_INVALID_PARAMETER will be returned)
		// The following extra flags can also be toggled :
		// QDC_VIRTUAL_MODE_AWARE : Windows 10+, support for virtual display modes (different than monitor hardxare resolution, because of OS settings like DPI scaling, remote displays, internal composition modes...). Using this flag, the DISPLAYCONFIG_PATH_INFO may contain information about the virtual mode and not the actual monitor EDID properties.
		// QDC_INCLUDE_HMD : include HMD in the active paths (only for QDC_ONLY_ACTIVE_PATHS)
		// QDC_VIRTUAL_REFRESH_RATE_AWARE : Windows 11+, support for virtual refresh rate, makes the application see the virtual refresh rate instead of the monintor EDID information (VRR/FreeSync/G-Sync, Dynamic Refresh Rate power modes)
		// See documentation : https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-querydisplayconfig

		const ::UINT32 flags{ QDC_ONLY_ACTIVE_PATHS };
		result = ::GetDisplayConfigBufferSizes(flags, &num_paths, &num_modes);
		if (result == ERROR_SUCCESS) {
			paths.resize(num_paths);
			modes.resize(num_modes);
			result = ::QueryDisplayConfig(flags, &num_paths, paths.data(), &num_modes, modes.data(), nullptr);
		}
	} while (result == ERROR_INSUFFICIENT_BUFFER);

	if (result != ERROR_SUCCESS)
	{
		return;
	}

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

		// std::wstring a(source.viewGdiDeviceName);
		// target.monitorDevicePath is a complex path like \\?\DISPLAY#HWP3279#5&464316f&0&UID135429#{e6f07b5f-ee97-4a90-b076-33f57bf4eaa7}
		// target.monitorFriendlyDeviceName is a user friendly name like HP E232
		// source.viewGdiDeviceName is the display root path name like \\.\DISPLAY3
		std::string target_display_name{ Earendil::Windows::WCharStrToString(source.viewGdiDeviceName) };
		// Alternatively use a string comparison function like _wcsicmp and check if != 0
		if (DisplayName != target_display_name)
		{
			continue;
		}
		
		// Display found
		DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO acInfo = {};
		acInfo.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO;
		acInfo.header.size = sizeof(acInfo);
		acInfo.header.adapterId = path.targetInfo.adapterId;
		acInfo.header.id = path.targetInfo.id;

		if (DisplayConfigGetDeviceInfo(&acInfo.header) == ERROR_SUCCESS)
		{
			bool hdr_supported = acInfo.advancedColorSupported;
			bool hdr_enabled = acInfo.advancedColorEnabled;
			bool wide_gamut = acInfo.wideColorEnforced;
		}

		return;
	}
}

/*

DISPLAYCONFIG_PATH_INFO paths[16];
DISPLAYCONFIG_MODE_INFO modes[16];
UINT32 pathCount = 16;
UINT32 modeCount = 16;

if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &pathCount, &modeCount) == ERROR_SUCCESS)
{
	std::vector<DISPLAYCONFIG_PATH_INFO> pathInfo(pathCount);
	std::vector<DISPLAYCONFIG_MODE_INFO> modeInfo(modeCount);

	if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &pathCount, pathInfo.data(), &modeCount, modeInfo.data(), nullptr) == ERROR_SUCCESS)
	{
		for (auto& path : pathInfo)
		{
			DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO acInfo = {};
			acInfo.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO;
			acInfo.header.size = sizeof(acInfo);
			acInfo.header.adapterId = path.targetInfo.adapterId;
			acInfo.header.id = path.targetInfo.id;

			if (DisplayConfigGetDeviceInfo(&acInfo.header) == ERROR_SUCCESS)
			{
				bool hdrSupported = acInfo.advancedColorSupported;
				bool hdrEnabled   = acInfo.advancedColorEnabled;
				bool wideGamut    = acInfo.wideColorEnforced;

				// Use these values
			}
		}
	}
}


*/