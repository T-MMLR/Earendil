#pragma once

#ifndef EARENDIL_COMMON_UTILS_WINDOWS_H
#define EARENDIL_COMMON_UTILS_WINDOWS_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <common/Result.h> // EmptyResult, Result
#include <graphics/IPlatformWindow.h> // IPlatformWindow
#include <graphics/DisplayMode.h> // MonitorHandle

#include <common/IncludeBeforeWindowsHeaders.h>

#include <windows.h> // WCHAR
#include <wrl.h> // ComPtr

#include <string> // std::string
#include <cstdint> // std::uint32_t
#include <memory> // std::shared_ptr

using Microsoft::WRL::ComPtr;

namespace Earendil::Windows
{
	struct WindowsVersionInfo
	{
	public:
		std::uint32_t Major;
		std::uint32_t Minor;
		std::uint32_t SDKBuildNumber;
	};

	// See : https://www.gaijin.at/en/infos/windows-version-numbers
	// Runtime windows versions
	namespace Versions
	{
		constexpr inline WindowsVersionInfo WIN_95{ .Major = 4u, .Minor = 0u, .SDKBuildNumber = 950u };
		constexpr inline WindowsVersionInfo WIN_98{ .Major = 4u, .Minor = 10u, .SDKBuildNumber = 1998u };
		constexpr inline WindowsVersionInfo WIN_2000{ .Major = 5u, .Minor = 0u, .SDKBuildNumber = 2195u };
		constexpr inline WindowsVersionInfo WIN_XP{ .Major = 5u, .Minor = 1u, .SDKBuildNumber = 2600u };
		constexpr inline WindowsVersionInfo WIN_VISTA{ .Major = 6u, .Minor = 0u, .SDKBuildNumber = 6000u };
		constexpr inline WindowsVersionInfo WIN_7{ .Major = 6u, .Minor = 1u, .SDKBuildNumber = 7600u };
		constexpr inline WindowsVersionInfo WIN_8{ .Major = 6u, .Minor = 2u, .SDKBuildNumber = 9200u };
		// Windows 10
		constexpr inline WindowsVersionInfo WIN_10_1507{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 10240u };
		constexpr inline WindowsVersionInfo WIN_10_1511{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 10586u };
		constexpr inline WindowsVersionInfo WIN_10_1607{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 14393u };
		// Windows 10 Creators Update
		constexpr inline WindowsVersionInfo WIN_10_1703{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 15063u };
		// Windows 10 Fall Creators Update
		constexpr inline WindowsVersionInfo WIN_10_1709{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 16299u };
		constexpr inline WindowsVersionInfo WIN_10_1803{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 17134u };
		constexpr inline WindowsVersionInfo WIN_10_1809{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 17763u };
		constexpr inline WindowsVersionInfo WIN_10_1903{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 18362u };
		constexpr inline WindowsVersionInfo WIN_10_1909{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 18363u };
		constexpr inline WindowsVersionInfo WIN_10_2004{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 19041u };
		constexpr inline WindowsVersionInfo WIN_10_20H2{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 19042u };
		constexpr inline WindowsVersionInfo WIN_10_21H1{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 19043u };
		constexpr inline WindowsVersionInfo WIN_10_21H2{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 19044u };
		constexpr inline WindowsVersionInfo WIN_10_22H2{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 19045u };
		// Windows 11
		constexpr inline WindowsVersionInfo WIN_11_21H2{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 22000u };
		constexpr inline WindowsVersionInfo WIN_11_22H2{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 22621u };
		constexpr inline WindowsVersionInfo WIN_11_23H2{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 22631u };
		constexpr inline WindowsVersionInfo WIN_11_24H2{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 26100u };
		constexpr inline WindowsVersionInfo WIN_11_25H2{ .Major = 10u, .Minor = 0u, .SDKBuildNumber = 26200u };
	}

	[[nodiscard]] EARENDIL_API extern bool IsRuntimeVersionGreaterOrEqual(WindowsVersionInfo Version);
	[[nodiscard]] EARENDIL_API extern Earendil::Result<WindowsVersionInfo, std::string> GetRuntimeWindowsVersion();

	[[nodiscard]] EARENDIL_API extern std::string WCharStrToString(const ::WCHAR *WStr);
	[[nodiscard]] EARENDIL_API extern Earendil::EmptyResult<std::string> BindStdHandlesToConsole();
	[[nodiscard]] EARENDIL_API extern std::string GetErrorCodeString(::DWORD ErrorID);
	[[nodiscard]] EARENDIL_API extern std::string GetLastErrorCodeString();
	[[nodiscard]] EARENDIL_API extern std::shared_ptr<Earendil::Graphics::IPlatformWindow> GetWindow(Earendil::Graphics::WindowHandle Window);
	[[nodiscard]] EARENDIL_API extern Earendil::Result<std::string, std::string> GetMonitorUserFriendlyName(Earendil::Graphics::MonitorHandle Monitor);
	[[nodiscard]] EARENDIL_API extern std::uint32_t GetRefCount(::ComPtr<::IUnknown> Object);
}

#endif // EARENDIL_COMMON_UTILS_WINDOWS_H