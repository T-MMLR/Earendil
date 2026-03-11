#include <graphics/WindowService_Windows.h>

#include <app/Application_Windows.h> // WindowsApplication
#include <common/Logger.h> // LOG_ERROR_BREAK, LOG_INFO
#include <common/Utils_Windows.h> // GetLastErrorCodeString
#include <graphics/Window_Windows.h> // WindowWindows

using namespace Earendil::Graphics;
using namespace Earendil::App;

WindowService_Windows::WindowService_Windows(WindowsApplication& App) : OwningApp{ App }
{
	// Initialize window class

    // Window class, common to all WindowWindows instances

    ::WNDCLASSEX window_class = { 0 };
    window_class.cbSize = sizeof(::WNDCLASSEX);
    // https://learn.microsoft.com/fr-fr/windows/win32/winmsg/window-class-styles
    // Redraw the entire window on horizontal or vertical movement or size adjustment
    window_class.style = CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = App.WindowProcedure;
    window_class.hInstance = App.GetApplicationHandle();
    window_class.hCursor = ::LoadCursor(NULL, IDC_ARROW);
    window_class.lpszClassName = WINDOWS_WINDOW_CLASS_NAME;
    const ::ATOM class_id{ ::RegisterClassEx(&window_class) };

    if (class_id == 0)
    {
        LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "RegisterClassEx for window class '{}' failed : '{}'.", WINDOWS_WINDOW_CLASS_NAME, Earendil::Windows::GetLastErrorCodeString());
        App.RequestTermination(EXIT_FAILURE);
        return;
    }

    LOG_INFO(WindowsApplication::WINDOWS_LOGGER, "RegisterClassEx succeded for window class : '{}'.", WINDOWS_WINDOW_CLASS_NAME);
}

WindowService_Windows::~WindowService_Windows()
{
    if (!::UnregisterClass(WINDOWS_WINDOW_CLASS_NAME, nullptr))
    {
        LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "UnregisterClass for window class '{}' failed : '{}'.", WINDOWS_WINDOW_CLASS_NAME, Earendil::Windows::GetLastErrorCodeString());
        return;
    }
}

std::shared_ptr<IPlatformWindow> WindowService_Windows::MakeWindow(const WindowInitialSettings& Desc)
{
    return std::make_shared<WindowWindows>(Desc, WINDOWS_WINDOW_CLASS_NAME, OwningApp);
}

std::shared_ptr<IPlatformWindow> WindowService_Windows::MakeExternalWindow(WindowHandle Window)
{
    ::HWND window_hwnd{ static_cast<::HWND>(Window) };
    if (!::IsWindow(window_hwnd))
    {
        return nullptr;
    }

    if (SetWindowLongPtr(window_hwnd, GWLP_WNDPROC, (LONG_PTR) OwningApp.WindowProcedure) == 0)
    {
        LOG_ERROR_BREAK(WindowsApplication::WINDOWS_LOGGER, "SetWindowLongPtr failed for external window with handle '{}' : '{}'.", Window, WINDOWS_WINDOW_CLASS_NAME);
    }
    return std::make_shared<WindowWindows>(Window, OwningApp);
}