#include <graphics/Color_Windows.h>

#include <common/Asserts.h> // ASSERT_N_EQUAL

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Devices.Display.Core.h>
#include <winrt/Windows.Graphics.DirectX.h>
#include <windows.devices.display.core.interop.h>
#include <wrl.h> // ComPtr

#include <Windows.Graphics.Display.Interop.h> // IDisplayInformationStaticsInterop
#include <winrt/Windows.Graphics.Display.h>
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