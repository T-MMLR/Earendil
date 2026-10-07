#include <graphics/Window_Windows.h>

#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT_EQUAL, UNREACHEABLE
#include <common/Logger.h> // LOG_ERROR_BREAK, LOG_WARN, LOG_INFO
#include <app/IPlatformApplication.h> // IPlatformApplication
#include <app/Application_Windows.h> // WindowsApplication
#include <common/Utils_Windows.h> // GetLastErrorCodeString

#include <tuple> // std::tie

using namespace Earendil::Graphics;
using namespace Earendil::App;

WindowWindows::WindowWindows(const WindowInitialSettings& Desc, ::LPCSTR WindowClassName, IPlatformApplication& OwningApp) : WindowsHwnd{ nullptr }, IsExternalWindow{ false }, OwningApplication { OwningApp }, WindowedStyle{ 0 }, CurrentScreenMode{ ScreenMode::WINDOWED }
{
	// Initialize styles once, they can not change as they are solely based on Desc
	WindowedStyle = GetWindowedStyle(Desc);
	FullscreenBorderlessWindowedStyle = GetFullscreenBorderlessStyle(Desc);
	CurrentScreenMode = Desc.InitialScreenMode;


	// This gracefully handles creating the window with the appropriate initial style for WINDOWED or FULLSCREEN
	const ::DWORD initial_window_style{ GetWindowStyle(Desc.InitialScreenMode) };

	// If any of the fullscreen mode, save windowed size to be able to switch to WINDOWED later
	WindowedXPos = 0l;
	WindowedYPos = 0l;
	WindowedWidth = static_cast<::LONG>(Desc.Width);
	WindowedHeight = static_cast<::LONG>(Desc.Height);

	const ::RECT initial_rect{
		.left = WindowedXPos,
		.top = WindowedYPos,
		.right = WindowedXPos + WindowedWidth,
		.bottom = WindowedYPos + WindowedHeight
	};

	const ::RECT adjusted_rect{ GetWantedWindowRect(Desc.InitialScreenMode, /*Ignored for fullscreen modes */ initial_rect, std::nullopt) };

	LOG_INFO(WindowsApplication::WINDOWS_LOGGER, "Creating new window with adjusted rect for style (x : {}, y : {}, w : {}, h : {}).", adjusted_rect.left, adjusted_rect.top, adjusted_rect.right - adjusted_rect.left, adjusted_rect.bottom - adjusted_rect.top);

	WindowsApplication& win_app{ dynamic_cast<WindowsApplication&>(OwningApplication) };

	WindowsHwnd = ::CreateWindow(
		WindowClassName,
		Desc.Title.value_or("Earendil Window").c_str(),
		initial_window_style,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		adjusted_rect.right - adjusted_rect.left,
		adjusted_rect.bottom - adjusted_rect.top,
		nullptr, // No parent window.
		nullptr, // No menus.
		win_app.GetApplicationHandle(),
		&win_app);

	// TODO : if WINDOWED, move to X/Y coordinates using SetWindowPosition
	
	if (WindowsHwnd == NULL)
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "CreateWindow failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}

	if (Desc.ShowOnCreate)
	{
		// TODO : passing SW_SHOW directly is ugly, get the one from WinMain
		std::ignore = ::ShowWindow(WindowsHwnd, SW_SHOW);
	}

	ASSERT_EQUAL(IsExternalWindow, false);
}

WindowWindows::WindowWindows(WindowHandle ExternalWindowHandle, IPlatformApplication& OwningApp) : WindowsHwnd{ static_cast<::HWND>(ExternalWindowHandle) }, IsExternalWindow{ true }, OwningApplication{ OwningApp }
{
	ASSERT_N_EQUAL(ExternalWindowHandle, nullptr);
	ASSERT_EQUAL(IsExternalWindow, true);
}

void WindowWindows::Close()
{
	ASSERT_N_EQUAL(WindowsHwnd, nullptr);

	if (!IsValid())
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "Tried to close an invalid window.");
		return;
	}

	// Sends WM_DESTROY (to this window and then all child windows) and WM_NCDESTROY once afterwards.
	if (!::DestroyWindow(WindowsHwnd))
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "DestroyWindow failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}
}

bool WindowWindows::IsValid() const
{
	if (WindowsHwnd == nullptr)
	{
		return false;
	}
	return ::IsWindow(WindowsHwnd);
}

void WindowWindows::SetWindowPosition(std::size_t X, std::size_t Y)
{
	ASSERT_N_EQUAL(WindowsHwnd, nullptr);

	if (CurrentScreenMode != ScreenMode::WINDOWED)
	{
		// TODO : log error
		return;
	}
}

void WindowWindows::SetWindowSize(std::size_t Width, std::size_t Height)
{
	ASSERT_N_EQUAL(WindowsHwnd, nullptr);

	if (CurrentScreenMode != ScreenMode::WINDOWED)
	{
		// TODO : log error
		return;
	}

	// const auto [x, y] = GetWindowPosition();

	::RECT current_client_rect{};
	if (!::GetClientRect(WindowsHwnd, &current_client_rect))
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "GetClientRect failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}

	// Apply new width and height
	current_client_rect.right = current_client_rect.left + static_cast<::LONG>(Width);
	current_client_rect.bottom = current_client_rect.top + static_cast<::LONG>(Height);

	const ::RECT adjusted_rect{ GetWantedWindowRect(ScreenMode::WINDOWED, current_client_rect, std::nullopt) };

	// SWP_NOMOVE ignores position change, X and Y parameters are ignored, can set to 0
	if (!::SetWindowPos(WindowsHwnd, HWND_TOPMOST,
		0 /* Ignored, could be : adjusted_rect.left */,
		0 /* Ignored, could be : adjusted_rect.top */,
		adjusted_rect.right - adjusted_rect.left,
		adjusted_rect.bottom - adjusted_rect.top,
		SWP_FRAMECHANGED | SWP_NOOWNERZORDER | SWP_NOMOVE))
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "SetWindowPos failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}

	// TODO : update WindowedWidth and WindowedHeight ?
}

void WindowWindows::SetWindowSizeAndPosition(std::size_t X, std::size_t Y, std::size_t Width, std::size_t Height)
{
	ASSERT_N_EQUAL(WindowsHwnd, nullptr);

	if (CurrentScreenMode != ScreenMode::WINDOWED)
	{
		// TODO : log error
		return;
	}

	const ::RECT wanted_client_rect{
		.left = static_cast<::LONG>(X),
		.top = static_cast<::LONG>(Y),
		.right = static_cast<::LONG>(X + Width),
		.bottom = static_cast<::LONG>(Y + Height)
	};

	const ::RECT adjusted_rect{ GetWantedWindowRect(ScreenMode::WINDOWED, wanted_client_rect, std::nullopt) };

	if (!::SetWindowPos(WindowsHwnd, HWND_TOPMOST,
		adjusted_rect.left,
		adjusted_rect.top,
		adjusted_rect.right - adjusted_rect.left,
		adjusted_rect.bottom - adjusted_rect.top,
		SWP_FRAMECHANGED | SWP_NOOWNERZORDER))
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "SetWindowPos failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}

	// TODO : update WindowedWidth and WindowedHeight ?
}

std::pair<std::size_t, std::size_t> WindowWindows::GetWindowPosition() const
{
	::RECT rect{};
	if (!::GetClientRect(WindowsHwnd, &rect))
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "GetClientRect failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return { 0, 0 };
	}
	return { static_cast<std::size_t>(rect.left), static_cast<std::size_t>(rect.top) };
}

std::pair<std::size_t, std::size_t> WindowWindows::GetWindowSize() const
{
	::RECT rect{};
	if (!::GetClientRect(WindowsHwnd, &rect))
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "GetClientRect failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return { 0, 0 };
	}
	return { static_cast<std::size_t>(rect.right - rect.left), static_cast<std::size_t>(rect.bottom - rect.top) };
}

void WindowWindows::SetToFront()
{

}

void WindowWindows::SetScreenMode(ScreenMode NewScreenMode, bool ResizeWindow)
{
	if (GetScreenMode() == NewScreenMode)
	{
		// if (!ResizeWindow || )
		// TODO : check if ResizeWindow is true and resolutions don't match, otherwise log error
		LOG_WARN(WindowsApplication::WINDOWS_LOGGER, "Called SetScreenMode while already in the target ScreenMode.");
	}

	switch (NewScreenMode)
	{
	case ScreenMode::FULLSCREEN:
		if (GetScreenMode() == ScreenMode::WINDOWED)
		{
			// Save current windowed rect for restoring later
			std::tie(WindowedXPos, WindowedYPos) = GetWindowPosition();
			std::tie(WindowedWidth, WindowedHeight) = GetWindowSize();
		}
		LOG_INFO(WindowsApplication::WINDOWS_LOGGER, "Called SetScreenMode with FULLSCREEN. Transition WINDOWED -> FULLSCREEN. Saving windowed infos : size {}x{}, position ({}, {}).", WindowedWidth, WindowedHeight, WindowedXPos, WindowedYPos);
		SetFullscreenBorderless(std::nullopt);
		break;
	case ScreenMode::FULLSCREEN_EXCLUSIVE:
		// Do nothing, this is handled by DXGI
		LOG_WARN(WindowsApplication::WINDOWS_LOGGER, "Called SetScreenMode for FULLSCREEN_EXCLUSIVE which has no effect on Windows and must be handled by the swapchain.");
		break;
	case ScreenMode::WINDOWED:
		RestoreWindowed();
		break;
	default:
		UNREACHEABLE();
		return;
	}

	CurrentScreenMode = NewScreenMode;

	ASSERT_EQUAL(GetScreenMode(), NewScreenMode);
}

ScreenMode WindowWindows::GetScreenMode() const
{
	return CurrentScreenMode;
}

bool WindowWindows::IsCurrentlyChangingScreenMode() const
{
	return IsChangingScreenMode;
}

void WindowWindows::SetTitle(const std::string& NewTitle)
{
	ASSERT_N_EQUAL(WindowsHwnd, nullptr);

	// See : https://learn.microsoft.com/en-us/archive/msdn-magazine/2015/july/c-using-stl-strings-at-win32-api-boundaries

	// c_str is NUL terminated while data is not
	if (!::SetWindowText(WindowsHwnd, NewTitle.c_str()))
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "SetWindowText with title '{}' failed : '{}'.", NewTitle, Earendil::Windows::GetLastErrorCodeString());
	}
}

WindowHandle WindowWindows::GetWindowHandle() const
{
	return WindowsHwnd;
}

bool WindowWindows::IsVisible() const
{
	return false;
}

void WindowWindows::SetVisible(bool Visible)
{
	ASSERT_N_EQUAL(WindowsHwnd, nullptr);
	// ::ShowWindow(WindowsHwnd, ShowWindowCommand);
	if (!Visible)
	{
		::ShowWindow(WindowsHwnd, SW_HIDE);
	}
}

void WindowWindows::AlertDrawAttention(WindowAlertAttention Alert)
{
	ASSERT_N_EQUAL(WindowsHwnd, nullptr);
	::UINT flash_count{Alert == WindowAlertAttention::ONCE ? 1u : 0u };
	::DWORD flags{ FLASHW_ALL };

	switch (Alert)
	{
	case WindowAlertAttention::UNTIL_FOCUSED:
		flags |= FLASHW_TIMERNOFG;
		break;
	case WindowAlertAttention::CONTINUOUS_START:
		flags |= FLASHW_TIMER;
		break;
	case WindowAlertAttention::CONTINUOUS_END:
		flags |= FLASHW_STOP;
		break;
	case WindowAlertAttention::ONCE:
		break;
	}

	::FLASHWINFO flash
	{
		.cbSize = sizeof(flash),
		.hwnd = WindowsHwnd,
		.dwFlags = flags,
		.uCount = flash_count
	};

	::FlashWindowEx(&flash);
}

void WindowWindows::SetFullscreenBorderless(std::optional<MonitorHandle> RestrictedMonitor)
{
	ASSERT_N_EQUAL(WindowsHwnd, nullptr);

	if (CurrentScreenMode != ScreenMode::WINDOWED)
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "Tried to set the window to fullscreen (exclusive or borderless) while already in fullscreen.");
		return;
	}

	ASSERT_EQUAL(IsChangingScreenMode, false);

	IsChangingScreenMode = true;

	// Make it cover the monitor; SWP_FRAMECHANGED applies new non-client metrics

	SetWindowLongPtr(WindowsHwnd, GWL_STYLE, FullscreenBorderlessWindowedStyle);

	// Resize window to cover screen

	::HMONITOR monitor{ nullptr };

	if (RestrictedMonitor.has_value())
	{
		monitor = static_cast<::HMONITOR>(RestrictedMonitor.value());
	}
	else
	{
		// If the window is minimized, it will use the previous rect before the window was minimized
		monitor = ::MonitorFromWindow(WindowsHwnd, MONITOR_DEFAULTTONEAREST);
	}

	ASSERT_N_EQUAL(monitor, nullptr);

	::MONITORINFO mi{};
	mi.cbSize = sizeof(mi);

	if (!GetMonitorInfo(monitor, &mi)) {
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "GetMonitorInfo failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		IsChangingScreenMode = false;
		return;
	}

	const ::LONG monitor_width{ mi.rcMonitor.right - mi.rcMonitor.left };
	const ::LONG monitor_height{ mi.rcMonitor.bottom - mi.rcMonitor.top };

	LOG_INFO(WindowsApplication::WINDOWS_LOGGER, "Called SetFullscreenBorderless. Monitor (provided by caller : {}) with resolution {}x{} at position ({}, {}).", RestrictedMonitor.has_value(), monitor_width, monitor_height, mi.rcMonitor.left, mi.rcMonitor.top);

	
	// Don't use as it will call AdjustClientRect, applying borders and unwanted offsets. Use the raw monitor rect.
	/*SetWindowSizeAndPosition(mi.rcMonitor.left, mi.rcMonitor.top,
		monitor_width,
		monitor_height);*/

	// This is not needed, ShowWindow with SW_MAXIMIZE will handle resizing and only send one WM_SIZE after SetWindowLongPtr
	/*if (!::SetWindowPos(WindowsHwnd, HWND_TOPMOST,
		mi.rcMonitor.left, mi.rcMonitor.top,
		monitor_width,
		monitor_height,
		SWP_FRAMECHANGED | SWP_NOOWNERZORDER))
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "SetWindowPos failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}*/

	// SetWindowPos(hWnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);

	::ShowWindow(WindowsHwnd, SW_MAXIMIZE);

	IsChangingScreenMode = false;
}

void WindowWindows::RestoreWindowed()
{
	ASSERT_N_EQUAL(WindowsHwnd, nullptr);

	if (CurrentScreenMode == ScreenMode::WINDOWED)
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "Tried to set the window to windowed while already windowed.");
		return;
	}

	ASSERT_EQUAL(IsChangingScreenMode, false);

	IsChangingScreenMode = true;

	LOG_INFO(WindowsApplication::WINDOWS_LOGGER, "Called RestoreWindowed. Window size {}x{} at position ({}, {}).", WindowedWidth, WindowedHeight, WindowedXPos, WindowedYPos);

	// Will trigger a first WM_SIZE because changing style will affect client area
	SetWindowLongPtr(WindowsHwnd, GWL_STYLE, WindowedStyle);

	SetWindowSizeAndPosition(WindowedXPos, WindowedYPos,
		WindowedWidth,
		WindowedHeight);

	::ShowWindow(WindowsHwnd, SW_SHOW);

	IsChangingScreenMode = false;
}

::RECT WindowWindows::GetWantedWindowRect(ScreenMode NewScreenMode, ::RECT WindowedClientRect, std::optional<MonitorHandle> FullscreenRestrictedMonitor)
{
	// Allow nullptr WindowsHwnd

	const ::DWORD wanted_style{ GetWindowStyle(NewScreenMode) };

	if (NewScreenMode == ScreenMode::WINDOWED)
	{
		if (!::AdjustWindowRect(&WindowedClientRect, wanted_style, FALSE))
		{
			LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "AdjustWindowRect failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
		return WindowedClientRect;
	}

	if (NewScreenMode == ScreenMode::FULLSCREEN_EXCLUSIVE)
	{
		// TODO : log warning
		return {};
	}


	// Resize window to cover screen

	::HMONITOR monitor{ nullptr };

	if (FullscreenRestrictedMonitor.has_value())
	{
		monitor = static_cast<::HMONITOR>(FullscreenRestrictedMonitor.value());
	}
	else if (WindowsHwnd)
	{
		// If the window is minimized, it will use the previous rect before the window was minimized
		monitor = ::MonitorFromWindow(WindowsHwnd, MONITOR_DEFAULTTONEAREST);
	}
	else
	{
		// monitor = ::MonitorFromRect(&WindowedClientRect, MONITOR_DEFAULTTOPRIMARY);
		monitor = ::MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
	}

	ASSERT_N_EQUAL(monitor, nullptr);

	::MONITORINFO mi{};
	mi.cbSize = sizeof(mi);

	if (!GetMonitorInfo(monitor, &mi)) {
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "GetMonitorInfo failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return {};

		// Use SM_CXFULLSCREEN as a fallback ?
	}

	return mi.rcMonitor;
}

::DWORD WindowWindows::GetWindowStyle(ScreenMode Mode) const
{
	switch (Mode)
	{
	case ScreenMode::FULLSCREEN:
		return FullscreenBorderlessWindowedStyle;
	case ScreenMode::FULLSCREEN_EXCLUSIVE:
		LOG_WARN(WindowsApplication::WINDOWS_LOGGER, "Tried to query the window style for FULLSCREEN_EXCLUSIVE while that shouldn't be needed as this mode is handled by the swapchain.");
		return FullscreenBorderlessWindowedStyle;
	case ScreenMode::WINDOWED:
		return WindowedStyle;
	default:
		UNREACHEABLE();
		return 0;
	}
}

::DWORD WindowWindows::GetCurrentWindowStyle() const
{
	return GetWindowStyle(CurrentScreenMode);
}
