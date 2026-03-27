#include <common/Utils_Windows.h>

#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <service/ServiceRegistry.h> // ServiceRegistry
#include <graphics/IWindowService.h> // IWindowService

#include <format> // std::format

using RtlGetVersionPtr = LONG(*)(PRTL_OSVERSIONINFOW);

using namespace Earendil::Windows;
using namespace Earendil::Graphics;
using namespace Earendil::Service;

bool Earendil::Windows::IsRuntimeVersionGreaterOrEqual(WindowsVersionInfo Version)
{
    // TODO : use GetRuntimeWindowsVersion
    // GetVersion and GetVersionEx have been deprecated in Windows 8
    // VerifyVersionInfo (A/W) has been deprecated in Windows 10, along with macros like IsWindowsBuildOrGreater() from VersionHelpers.h
    // To reliably get OS version info, without an app manifest, RtlGetVersion should be used. It is the kernel equivalent of GetVersionEx.
    // https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-rtlgetversion?redirectedfrom=MSDN

    // See : https://learn.microsoft.com/en-us/windows/win32/sysinfo/targeting-your-application-at-windows-8-1
    
    // User mode face of the kernel
    ::HMODULE kernel_module{ ::GetModuleHandleW(L"ntdll.dll") };
    ASSERT_N_EQUAL(kernel_module, nullptr);

    const ::FARPROC func{ ::GetProcAddress(kernel_module, "RtlGetVersion") };
    if (!func)
    {
        // TODO : log error
        return false;
    }

	::RTL_OSVERSIONINFOW version_info{ 0 };
    version_info.dwOSVersionInfoSize = sizeof(version_info);

    // 0 == STATUS_SUCCESS
    if (((RtlGetVersionPtr)(func))(&version_info) != 0)
    {
        return false;
    }

	return (version_info.dwMajorVersion > Version.Major) ||
		(version_info.dwMajorVersion == Version.Major && version_info.dwBuildNumber >= 17134);
}

Earendil::Result<WindowsVersionInfo, std::string> Earendil::Windows::GetRuntimeWindowsVersion()
{
    // GetVersion and GetVersionEx have been deprecated in Windows 8
    // VerifyVersionInfo (A/W) has been deprecated in Windows 10, along with macros like IsWindowsBuildOrGreater() from VersionHelpers.h
    // To reliably get OS version info, without an app manifest, RtlGetVersion should be used. It is the kernel equivalent of GetVersionEx.
    // https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-rtlgetversion?redirectedfrom=MSDN

    // See : https://learn.microsoft.com/en-us/windows/win32/sysinfo/targeting-your-application-at-windows-8-1

    // User mode face of the kernel
    const ::HMODULE kernel_module{ ::GetModuleHandleW(L"ntdll.dll") };
    ASSERT_N_EQUAL(kernel_module, nullptr);

    const ::FARPROC func{ ::GetProcAddress(kernel_module, "RtlGetVersion") };
    if (!func)
    {
        return Earendil::Error<std::string>(std::format("Could not get symbol RtlGetVersion from ntdll.dll : '{}'.", GetLastErrorCodeString()));
    }

    ::RTL_OSVERSIONINFOW version_info{ 0 };
    version_info.dwOSVersionInfoSize = sizeof(version_info);

    // 0 == STATUS_SUCCESS
    if (((RtlGetVersionPtr)(func))(&version_info) != 0)
    {
        return Earendil::Error<std::string>("Could not get windows version using RtlGetVersion.");
    }

    return Earendil::Valid<WindowsVersionInfo>({
        .Major = version_info.dwMajorVersion,
        .Minor = version_info.dwMinorVersion,
        .SDKBuildNumber = version_info.dwBuildNumber,
    });
}




std::string Earendil::Windows::WCharStrToString(const ::WCHAR *WStr)
{
	if (WStr)
	{
		// Convert wide char windows string (null-terminated, hence the "-1" input size parameter) to UTF-8 multibyte char string
		// By specifying a 0 size output, the function returns the number of chars needed (including null character)
        const int NumCharsIncludingNull{ ::WideCharToMultiByte(CP_UTF8, 0, WStr, -1, NULL, 0, NULL, NULL) };
        const int NumCharsWithoutNull{ NumCharsIncludingNull - 1 };
        if (NumCharsWithoutNull <= 0)
        {
            return std::string{};
        }
		// Create a string from an empty buffer, with NumCharsWithoutNull characters reserved, as we don't want the terminating NULL character
		std::string str(static_cast<size_t>(NumCharsWithoutNull), 0);

		::WideCharToMultiByte(CP_UTF8, 0, WStr, -1, str.data(), NumCharsWithoutNull, NULL, NULL);
		return str;
	}
	else
	{
		return std::string{};
	}
}

// https://gist.github.com/kingseva/a918ec66079a9475f19642ec31276a21
Earendil::EmptyResult<std::string> Earendil::Windows::BindStdHandlesToConsole()
{
    ::errno_t error;
    ::FILE *ignored = 0;
    // Redirect the CRT standard input, output, and error handles to the console
    error = ::freopen_s(&ignored, "CONIN$", "r", stdin);
    if (error != 0)
    {
        return Earendil::Error<std::string>("freopen_s failed on CONIN$ for stdin.");
    }
    error = ::freopen_s(&ignored, "CONOUT$", "w", stderr);
    if (error != 0)
    {
        return Earendil::Error<std::string>("freopen_s failed on CONOUT$ for stderr.");
    }
    error = ::freopen_s(&ignored, "CONOUT$", "w", stdout);
    if (error != 0)
    {
        return Earendil::Error<std::string>("freopen_s failed on CONOUT for stdout.");
    }

    // Note that there is no CONERR$ file
    ::HANDLE hStdout = ::CreateFile("CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

    if (hStdout == INVALID_HANDLE_VALUE)
    {
        // TODO : log error from GetLastError
        return Earendil::Error<std::string>("CreateFile failed on CONOUT$.");
    }

    ::HANDLE hStdin = ::CreateFile("CONIN$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

    if (hStdin == INVALID_HANDLE_VALUE)
    {
        // TODO : log error from GetLastError
        return Earendil::Error<std::string>("CreateFile failed on CONIN$.");
    }

    ::BOOL success;

    success = ::SetStdHandle(STD_OUTPUT_HANDLE, hStdout);

    if (!success)
    {
        // TODO : log error from GetLastError
        return Earendil::Error<std::string>("SetStdHandle failed on CONOUT$ for output handle.");
    }

    success = ::SetStdHandle(STD_ERROR_HANDLE, hStdout);

    if (!success)
    {
        // TODO : log error from GetLastError
        return Earendil::Error<std::string>("SetStdHandle failed on CONOUT$ for error handle.");
    }

    success = ::SetStdHandle(STD_INPUT_HANDLE, hStdin);

    if (!success)
    {
        // TODO : log error from GetLastError
        return Earendil::Error<std::string>("SetStdHandle failed on CONIN$ for input handle.");
    }

    std::wclog.clear();
    std::clog.clear();
    std::wcout.clear();
    std::cout.clear();
    std::wcerr.clear();
    std::cerr.clear();
    std::wcin.clear();
    std::cin.clear();

    return Earendil::EmptyResult<std::string>();
}

std::string Earendil::Windows::GetErrorCodeString(::DWORD ErrorID)
{
    if (ErrorID == static_cast<::DWORD>(0))
    {
        return std::string();
    }

    ::LPSTR message_str_buffer{ nullptr };

    std::size_t size{ ::FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL, ErrorID, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (::LPSTR) &message_str_buffer, 0, NULL) };

    std::string message{ message_str_buffer, size };

    ::LocalFree(message_str_buffer);

    return message;
}

std::string Earendil::Windows::GetLastErrorCodeString()
{
    return ::GetErrorCodeString(::GetLastError());
}

std::shared_ptr<IPlatformWindow> Earendil::Windows::GetWindow(WindowHandle Window)
{
    ASSERT_N_EQUAL(Window, nullptr);

    const ::HWND window_hwnd{ static_cast<::HWND>(Window) };

    if (!::IsWindow(window_hwnd))
    {
        return nullptr;
    }

	ServiceRegistry& service_registry{ ServiceRegistry::GetInstance() };
	if (IWindowService* const window_service{ service_registry.GetPreferredImplementation<IWindowService>() })
	{
        return window_service->GetWindow(Window);
	}
    return nullptr;
}
