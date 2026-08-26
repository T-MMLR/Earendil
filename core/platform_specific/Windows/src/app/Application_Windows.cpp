#include <app/Application_Windows.h>

#include <app/CommandLine.h> // CommandLine
#include <common/Utils_Windows.h> // WCharStrToString, GetWindow
#include <common/Logger.h> // LOG_ERROR_BREAK
#include <common/Asserts.h> // ASSERT_CALLED_ONCE
#include <graphics/WindowService_Windows.h> // WindowService_Windows
#include <service/ServiceRegistry.h> // ServiceRegistry

#include <processenv.h> // GetCommandLineW
#include <shellapi.h> // CommandLineToArgvW
#include <vector> // std::vector

using namespace Earendil::App;
using namespace Earendil::Graphics;

WindowsApplication::WindowsApplication(const CommandLine& CommandLineArguments, ::HINSTANCE AppHandle) : Earendil::App::IPlatformApplication{CommandLineArguments}, CurrentApplicationHandle{AppHandle}, AppLoop{*this}, WindowHwnd{ NULL }
{
}

::HINSTANCE WindowsApplication::GetApplicationHandle() const
{
	return CurrentApplicationHandle;
}

int WindowsApplication::GetExitCode() const
{
    return ExitCode;
}

/* static */ LRESULT WindowsApplication::WindowProcedure(::HWND hwnd, ::UINT uMsg, ::WPARAM wParam, ::LPARAM lParam)
{
    WindowsApplication *const app{ reinterpret_cast<WindowsApplication*>(GetWindowLongPtr(hwnd, GWLP_USERDATA)) };
    std::shared_ptr<IPlatformWindow> window{ Earendil::Windows::GetWindow(hwnd) };

    // We first initialize the user data window pointer when receiving the WM_CREATE message
    if (!app && uMsg != WM_CREATE)
    {
        LOG_INFO(WINDOWS_LOGGER, "Received message {} while WM_CREATE hasn't been received yet (app is nullptr : {}).", uMsg, app == nullptr);
        return ::DefWindowProc(hwnd, uMsg, wParam, lParam);
    }

	if (!window)
	{
		LOG_WARN(WINDOWS_LOGGER, "Couldn't find IApplicationInstance registered in IWindowService in window procedure.");
	}

    // See all values : https://learn.microsoft.com/fr-fr/windows/win32/winmsg/window-notifications
    // Look at the documentation of each value to know which LRESULT value to return.
    switch (uMsg)
    {
    case WM_CLOSE: // Window or application should terminate.
    {
        LOG_INFO(WINDOWS_LOGGER, "Received message WM_CLOSE.");
        if (window && window->IsValid())
        {
            window->Close();
        }
        else if (::IsWindow(hwnd))
        {
            ::DestroyWindow(hwnd); // Sends WM_DESTROY (to this window and then all child windows) and WM_NCDESTROY once afterwards.
        }
        return 0;
    }
    case WM_DESTROY:
    {
        // Poorly named, just minimizes window, calls ShowWindow with SW_MINIMIZE
        ::CloseWindow(hwnd);
        ::PostQuitMessage(0); // Triggers a WM_QUIT, which won't be received by this window procedure
        LOG_INFO(WINDOWS_LOGGER, "Received message WM_DESTROY.");
        return 0;
    }
    // Unused in this application -> case WM_NCDESTROY: // Message sent once before the non-client area is destroyed (title bar, menu bar, window frame)

    case WM_CHILDACTIVATE:
        return 0;
    case WM_CREATE: // Called after a CreateWindow/CreateWindowEx call, but before the window is visible.
    {
        LOG_INFO(WINDOWS_LOGGER, "Received message WM_CREATE.");
        const ::LPCREATESTRUCT create_struct{ reinterpret_cast<::LPCREATESTRUCT>(lParam) };
        // SetWindowLongPtr returns the previous value or 0 in case of an error. A value of 0 can also be returned if it was the previous value.
        // First, clear last error
        SetLastError(0);
        // Then, call SetWindowLongPtr and if the return type is 0 and GetLastError() returns a non-zero value, then it failed
        if (SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<::LONG_PTR>(create_struct->lpCreateParams)) == 0 && GetLastError())
        {
			LOG_ERROR_BREAK(WINDOWS_LOGGER, "Function SetWindowLongPtr failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
            return -1;
        }
        return 0; // Return 0 to continue normally, and -1 to destroy the window (causing CreatWindow/CreateWindowEx to return NULL).
    }
    case WM_PAINT: // Called when UpdateWindow or RedrawWindow is called
    {
        // Disabled to avoid spam : LOG_INFO(WINDOWS_LOGGER, "Received message WM_PAINT.");
        app->AppLoop.OnBeforeRenderFrame();
        app->AppLoop.OnRenderFrame();
        app->AppLoop.OnPostRenderFrame();
        return 0;
    }
    case WM_DISPLAYCHANGE: // Sent to all windows when display resolution has changed
    {
        LOG_INFO(WINDOWS_LOGGER, "Received message WM_DISPLAYCHANGE.");
        // wParam contains the new bit depth of the display (in bits per pixel)
        // lParam contains the new resolution of the display. In the half low order bits is the horizontal resolution, the vertical resolution being in the high order bits.
        app->AppLoop.OnDisplayChanged();
        return 0;
    }
    case WM_SIZE:
    {
        // wParam is the window resizing type :
        // - SIZE_MAXHIDE : window has been maximized, sent to all popups
        // - SIZE_MAXIMIZED : window has been maximized
        // - SIZE_MAXSHOW : sent to all popups when a window has been restored to its original size
        // - SIZE_MINIMIZED : window has been minimized
        // - SIZE_RESTORED : any resize
        // lParam contains the new resolution. In the half low order bits is the horizontal resolution, the vertical resolution being in the high order bits.
        const int new_width{ LOWORD(lParam) };
        const int new_height{ HIWORD(lParam) };
        const WindowSizeType resize_type{ Win32ResizingParamToResizeType(wParam) };
        LOG_INFO(WINDOWS_LOGGER, "Received message WM_SIZE (new resolution : {}x{}). Resize type : {}.", new_width, new_height, fmt::underlying(resize_type));
        app->AppLoop.OnResize(new_width, new_height, resize_type);
        return 0;
    }
    case WM_SIZING: // Sent to a window being resized by user (dragging one of the edges)
    {
        LOG_INFO(WINDOWS_LOGGER, "Received message WM_SIZING.");
        // TODO : use SetSource size if size is lower
        return 0;
    }
    case WM_SYSKEYDOWN:
    {
        // Sent to the focused window when pressing F10 or ALT+another key.
        // If no window has focus, the event gets sent to the active window.
        // wParam is the key code of the second key being pressed in the ALT+key combination
        return 0;
    }
    default:
        return ::DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
}

void WindowsApplication::DeclareDeviceRemovalSupport()
{
    ASSERT_CALLED_ONCE();

    static const std::string DXGI_LIBRARY_NAME{ "dxgi.dll" };
    // DXGI 1.6 function
    // It doesn't matter which graphics API you use later (Vulkan, D3D).
    static const std::string DXGI_SYMBOL_NAME{ "DXGIDeclareAdapterRemovalSupport" };

    // This is a trick. Since we don't know where dxgi.dll is (probably under System32), we pass the second argument as false
    // This will force the call to LoadLibraryEx to be without any flag, which will use the default searching logic of windows
    // If we were to use any of the "search path" flags, even enabling as many as possible, it wouldn't search where dxgi.dll is
    const Result<Plugin::LibraryHandle, std::string> load_result{ Earendil::Plugin::PlatformLoadLibrary(DXGI_LIBRARY_NAME, false) };

    if (load_result.IsValid())
    {
        const Plugin::LibraryHandle ModuleHandle{ load_result.ValidValue() };
        const Result<Plugin::LibrarySymbolHandle, std::string> symbol_result{ Earendil::Plugin::PlatformFindLibrarySymbol(ModuleHandle, DXGI_SYMBOL_NAME) };
        if (symbol_result.IsValid())
        {
            using DeclareAdapterRemovalSupportFunction = HRESULT(*)();
            const HRESULT adapter_removal_result{ ((DeclareAdapterRemovalSupportFunction) symbol_result.ValidValue())() };

            if (FAILED(adapter_removal_result))
            {
                if (adapter_removal_result == DXGI_ERROR_INVALID_CALL)
                {
					LOG_ERROR_BREAK(WINDOWS_LOGGER, "Function '{}' from dynamic library '{}' failed : called after D3D device creation.", DXGI_SYMBOL_NAME, DXGI_LIBRARY_NAME);
                }
                else if (adapter_removal_result == DXGI_ERROR_ALREADY_EXISTS)
                {
                    LOG_ERROR_BREAK(WINDOWS_LOGGER, "Function '{}' from dynamic library '{}' failed : called multiple time for this process.", DXGI_SYMBOL_NAME, DXGI_LIBRARY_NAME);
                }
                else
                {
					LOG_ERROR_BREAK(WINDOWS_LOGGER, "Function '{}' from dynamic library '{}' failed : '{}'.", DXGI_SYMBOL_NAME, DXGI_LIBRARY_NAME, Earendil::Windows::GetLastErrorCodeString());
                }
            }

            std::ignore = Earendil::Plugin::PlatformFreeLibrary(ModuleHandle);
        }
        else
        {
            std::ignore = Earendil::Plugin::PlatformFreeLibrary(ModuleHandle);
			LOG_ERROR_BREAK(WINDOWS_LOGGER, "Could not find function '{}' from dynamic library '{}' : '{}'.", DXGI_SYMBOL_NAME, DXGI_LIBRARY_NAME, symbol_result.ErrorValue());
        }
    }
    else
    {
		LOG_ERROR_BREAK(WINDOWS_LOGGER, "Could not load dynamic library '{}' : '{}'.", DXGI_SYMBOL_NAME, DXGI_LIBRARY_NAME, load_result.ErrorValue());
    }
}

void WindowsApplication::Run()
{
    if (AllocConsole() == 0)
    {
		LOG_ERROR_BREAK(WINDOWS_LOGGER, "AllocConsole failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
        this->ExitCode = EXIT_FAILURE;
        return;
    }

    const Earendil::EmptyResult<std::string> result{ Earendil::Windows::BindStdHandlesToConsole() };
    if (result.IsError())
    {
		LOG_ERROR_BREAK(WINDOWS_LOGGER, "BindStdHandlesToConsole failed : '{}'.", result.ErrorValue());
        this->ExitCode = EXIT_FAILURE;
        return;
    }

    DeclareDeviceRemovalSupport();
    // See : https://learn.microsoft.com/en-us/windows/win32/hidpi/high-dpi-desktop-application-development-on-windows
    // Instead of bitmap stretching, will send a WM_DPICHANGED message
    ::SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    ASSERT_EQUAL(WindowService, nullptr);

    // Register WindowService_Windows
    Earendil::Service::ServiceRegistry& Registry{ Earendil::Service::ServiceRegistry::GetInstance() };
    WindowService = new WindowService_Windows(*this);
    Registry.RegisterImplementation<IWindowService>(WindowService);

    WindowInitialSettings desc
    {
        .Title = "Earendil Window [Windows]",
        .Width = 100,
        .Height = 100,
        .ShowOnCreate = true
    };

    std::shared_ptr<IPlatformWindow> window{ WindowService->CreateAndRegisterWindow(desc) };

    WindowHwnd = static_cast<::HWND>(window->GetWindowHandle());

    AppLoop.OnApplicationLoopInitialize();

    ::MSG msg = {};
    while (msg.message != WM_QUIT)
    {
        // Process any messages in the queue.
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    Registry.UnregisterImplementation<IWindowService>(WindowService);
    delete WindowService;
    WindowService = nullptr;

    // For WM_QUIT :
    // wParam contains the exit code.
    // lParam contains nothing.
    // It is a special message, that won't be dispatched to the window procedure.

    this->ExitCode = static_cast<int>(msg.wParam);

    AppLoop.OnApplicationLoopDeinitialize();
}

void Earendil::App::WindowsApplication::RequestTermination(int ExitCode, bool Instant /* = false*/)
{
    this->ExitCode = ExitCode;
    if (this->WindowHwnd && !Instant)
    {
        SendMessage(this->WindowHwnd, WM_CLOSE, 0, 0);
    }
    else
    {
        std::exit(ExitCode);
    }
}

Earendil::App::WindowsApplication Earendil::App::WindowsApplication::CreateWindowsApplications(HINSTANCE AppHandle)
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
		LOG_ERROR_BREAK(WINDOWS_LOGGER, "CommandLineToArgW failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
    }

    std::vector<std::string> args_list(argc);
    for (std::size_t i{ 0 }; i < argc; i++)
    {
        args_list.emplace_back(Earendil::Windows::WCharStrToString(argv[i]));
    }

    // When the function succeeds, the value is NULL
    if (::LocalFree(argv) != NULL)
    {
		LOG_ERROR_BREAK(WINDOWS_LOGGER, "LocalFree of argv failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
        // return Error<std::string>("Error : LocalFree failed.");
    }

    Earendil::App::CommandLine command_line{ args_list };

    return Earendil::App::WindowsApplication{ command_line, AppHandle };
}

Earendil::App::WindowSizeType Earendil::App::WindowsApplication::Win32ResizingParamToResizeType(WPARAM wParam)
{
    // SIZE_MAXHIDE and SIZE_MAXSHOW are sent to popups
    // Here we only have a window, we are safe
    switch (wParam)
    {
    case SIZE_MINIMIZED:
        return Earendil::App::WindowSizeType::MINIMIZED;
    case SIZE_MAXIMIZED:
        return Earendil::App::WindowSizeType::MAXIMIZED;
    default:
        return Earendil::App::WindowSizeType::UNKNOWN;
    }
}

Earendil::Graphics::WindowHandle Earendil::App::WindowsApplication::GetWindowHandle() const
{
    return WindowHwnd;
}
