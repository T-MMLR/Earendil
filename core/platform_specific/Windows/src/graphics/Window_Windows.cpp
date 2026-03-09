#include <graphics/Window_Windows.h>

#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <app/IPlatformApplication.h> // IPlatformApplication

using namespace Earendil::Graphics;

WindowWindows::WindowWindows(const WindowInitialSettings& Desc, Earendil::App::IPlatformApplication& OwningApp) : OwningApplication{ OwningApp }
{
	/*static constexpr ::DWORD window_style{WS_OVERLAPPEDWINDOW};

	const ::HWND window_hwnd{ ::CreateWindow(
		window_class.lpszClassName,
		Desc.Title.value_or("Earendil Window").c_str(),
		window_style,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		window_rect.right - window_rect.left,
		window_rect.bottom - window_rect.top,
		nullptr, // No parent window.
		nullptr, // No menus.
		dynamic_cast<WindowsApplication>(OwningApplication).GetApplicationHandle(),
		this) };*/



	ASSERT_EQUAL(IsExternalWindow, false);
}

WindowWindows::WindowWindows(WindowHandle ExternalWindowHandle, Earendil::App::IPlatformApplication& OwningApp) : WindowsHwnd{ static_cast<::HWND>(ExternalWindowHandle) }, IsExternalWindow{ true }, OwningApplication{ OwningApp }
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
