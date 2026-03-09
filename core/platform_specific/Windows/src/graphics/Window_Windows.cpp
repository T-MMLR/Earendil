#include <graphics/Window_Windows.h>

#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT_EQUAL, UNREACHEABLE
#include <common/Logger.h> // LOG_ERROR_BREAK
#include <app/IPlatformApplication.h> // IPlatformApplication
#include <app/Application_Windows.h> // WindowsApplication
#include <common/Utils_Windows.h> // GetLastErrorCodeString

using namespace Earendil::Graphics;
using namespace Earendil::App;

WindowWindows::WindowWindows(const WindowInitialSettings& Desc, ::LPCSTR WindowClassName, IPlatformApplication& OwningApp) : WindowsHwnd{ nullptr }, IsExternalWindow{ false }, OwningApplication { OwningApp }, WindowedStyle{ 0 }, CurrentScreenMode{ ScreenMode::WINDOWED }
{
	// See : https://learn.microsoft.com/en-us/windows/win32/winmsg/window-styles
	const ::DWORD window_style{ GetStyle(Desc.InitialScreenMode) };

	::RECT window_rect{ 0l, 0l, static_cast<::LONG>(Desc.Width), static_cast<::LONG>(Desc.Height) };
	// Calculate the required window size (based on provided style, which might take into account title bar and borders) from input client area
	if (!::AdjustWindowRect(&window_rect, window_style, FALSE))
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "AdjustWindowRect failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}

	WindowsApplication& win_app{ dynamic_cast<WindowsApplication&>(OwningApplication) };

	WindowsHwnd = ::CreateWindow(
		WindowClassName,
		Desc.Title.value_or("Earendil Window").c_str(),
		window_style,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		window_rect.right - window_rect.left,
		window_rect.bottom - window_rect.top,
		nullptr, // No parent window.
		nullptr, // No menus.
		win_app.GetApplicationHandle(),
		&win_app);
	
	if (WindowsHwnd == NULL)
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "CreateWindow failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}

	if (Desc.ShowOnCreate)
	{
		// TODO : passing SW_SHOW directly is ugly, get the one from WinMain
		std::ignore = ::ShowWindow(WindowsHwnd, SW_SHOW);
	}

	// TODO : handle this
	CurrentScreenMode = Desc.InitialScreenMode;

	// SetScreenMode(CurrentScreenMode);

	ASSERT_EQUAL(IsExternalWindow, false);
}

WindowWindows::WindowWindows(WindowHandle ExternalWindowHandle, IPlatformApplication& OwningApp) : WindowsHwnd{ static_cast<::HWND>(ExternalWindowHandle) }, IsExternalWindow{ true }, OwningApplication{ OwningApp }
{
	ASSERT_N_EQUAL(ExternalWindowHandle, nullptr);
	ASSERT_EQUAL(IsExternalWindow, true);
}

void WindowWindows::Deinitialize()
{
}

void WindowWindows::SetWindowPosition(std::size_t X, std::size_t Y)
{

}

void WindowWindows::SetWindowSize(std::size_t Width, std::size_t Height)
{

}

void WindowWindows::SetWindowSizeAndPosition(std::size_t X, std::size_t Y, std::size_t Width, std::size_t Height)
{

}

void WindowWindows::SetToFront()
{

}

void WindowWindows::SetScreenMode(ScreenMode NewScreenMode)
{
	
}

ScreenMode WindowWindows::GetScreenMode() const
{
	return ScreenMode();
}

void WindowWindows::SetTitle(const std::string& NewTitle)
{
	ASSERT_N_EQUAL(WindowsHwnd, nullptr);

	// See : https://learn.microsoft.com/en-us/archive/msdn-magazine/2015/july/c-using-stl-strings-at-win32-api-boundaries

	// c_str is NUL terminated while data is not
	if (!::SetWindowText(WindowsHwnd, NewTitle.c_str()))
	{
		// TODO : log error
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
	// ::ShowWindow(WindowsHwnd, ShowWindowCommand);
	if (!Visible)
	{
		::ShowWindow(WindowsHwnd, SW_HIDE);
	}
}

void WindowWindows::SetFullscreenBorderless()
{
	ASSERT_N_EQUAL(WindowsHwnd, nullptr);

	if (CurrentScreenMode != ScreenMode::WINDOWED)
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "Tried to set the window to fullscreen (exclusive or borderless) while already in fullscreen.");
		return;
	}

	// Make it cover the monitor; SWP_FRAMECHANGED applies new non-client metrics

	// Set window borderless
	WindowedStyle = static_cast<::DWORD>(GetWindowLongPtr(WindowsHwnd, GWL_STYLE));
	::LONG_PTR new_style{ WindowedStyle };
	new_style &= ~WS_OVERLAPPEDWINDOW;
	new_style |= WS_POPUP;
	SetWindowLongPtr(WindowsHwnd, GWL_STYLE, new_style);

	/*::SetWindowPos(WindowHwnd, HWND_TOPMOST,
		mi.rcMonitor.left, mi.rcMonitor.top,
		monitor_width,
		monitor_height,
		SWP_FRAMECHANGED | SWP_NOOWNERZORDER);*/
	::ShowWindow(WindowsHwnd, SW_SHOW);
}

void WindowWindows::RestoreWindowed()
{
	ASSERT_N_EQUAL(WindowsHwnd, nullptr);

	if (CurrentScreenMode == ScreenMode::WINDOWED)
	{
		LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "Tried to set the window to windowed while already windowed.");
		return;
	}

	SetWindowLongPtr(WindowsHwnd, GWL_STYLE, WindowedStyle);
}
