#include <app/Application_Windows.h>

#include <app/CommandLine.h> // CommandLine

#include <common/Utils_Windows.h> // WCharStrToString

#include <processenv.h> // GetCommandLineW
#include <shellapi.h> // CommandLineToArgvW

#include <vector> // std::vector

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

    this->ExitCode = static_cast<int>(msg.wParam);
}

Earendil::Result<Earendil::App::WindowsApplication, std::string> Earendil::App::WindowsApplication::CreateWindowsApplications(HINSTANCE AppHandle)
{
    LPWSTR *argv{ nullptr };
    int argc{ 0 };

    // GetCommandLine is a macro that is defined to either A or W version
    // There is only CommandLineToArgvW, no CommandLineToArgvA
    // GetCommandLineW returns a LPWSTR (a single wide null-terminated string). No need to free it,
    // lifetime is managed by the OS. This command-line string includes the program name, as opposed to lpCmdLine.
    argv = ::CommandLineToArgvW(::GetCommandLineW(), &argc);
    if (argv == NULL)
    {
        // TODO : log error from GetLastError
        return Error<std::string>("Error : CommandLineToArgvW failed.");
    }

    std::vector<std::string> args_list(argc);
    for (std::size_t i{ 0 }; i < argc; i++)
    {
        args_list.emplace_back(Earendil::Windows::WCharStrToString(argv[i]));
    }

    // When the function succeeds, the value is NULL
    if (::LocalFree(argv) != NULL)
    {
        // TODO : log error from GetLastError
        return Error<std::string>("Error : LocalFree failed.");
    }

    Earendil::App::CommandLine command_line{ args_list };


    return Valid(WindowsApplication{ command_line, AppHandle });
}
