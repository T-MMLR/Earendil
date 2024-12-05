#include "Application_Windows.h"

Earendil::App::WindowsApplication::WindowsApplication(const CommandLine &CommandLineArguments, HINSTANCE AppHandle) : Earendil::App::IApplication{CommandLineArguments}, CurrentApplicationHandle{AppHandle}
{
}

HINSTANCE Earendil::App::WindowsApplication::GetApplicationHandle() const
{
	return CurrentApplicationHandle;
}

int Earendil::App::WindowsApplication::GetExitCode() const
{
    return ExitCode;
}

LRESULT Earendil::App::WindowsApplication::WindowProcedure(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    // See all values : https://learn.microsoft.com/fr-fr/windows/win32/winmsg/window-notifications
    // Look at the documentation of each value to know which LRESULT value to return.
    switch (uMsg)
    {
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        CloseWindow(hwnd);
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
}

void Earendil::App::WindowsApplication::Run()
{
    WNDCLASSEX windowClass = { 0 };
    windowClass.cbSize = sizeof(WNDCLASSEX);
    // https://learn.microsoft.com/fr-fr/windows/win32/winmsg/window-class-styles
    // Redraw the entire window on horizontal or vertical movement or size adjustment
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = nullptr; // WindowProcedure;
    windowClass.hInstance = this->CurrentApplicationHandle;
    windowClass.hCursor = LoadCursor(NULL, IDC_ARROW);
    windowClass.lpszClassName = "Earendil";
    RegisterClassEx(&windowClass);

    MSG msg = {};
    while (msg.message != WM_QUIT)
    {
        // Process any messages in the queue.
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    // For WM_QUIT :
    // wParam contains the exit code.
    // lParam contains nothing.
    // It is a special message, taht won't be dispactched to the window procedure.

    this->ExitCode = msg.wParam;
}
