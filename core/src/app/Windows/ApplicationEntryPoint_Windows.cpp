#include <app/CommandLine.h> // CommandLine
#include "Application_Windows.h" // WindowsApplication

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#include <windows.h> // GetLastError

#include <processenv.h> // GetCommandLineW
#include <shellapi.h> // CommandLineToArgvW

#include <cstdlib> // EXIT_SUCCESS, std::string
#include <string> // std::string
#include <vector> // std::vector

static std::string WCharStrToString(const WCHAR *WStr)
{
	if (WStr)
	{
		// Convert wide char windows string (null-terminated, hence the "-1" input size parameter) to UTF-8 multibyte char string
		// By specifying a 0 size output, the function returns the number of chars needed (including null character)
		int NumCharsIncludingNull = ::WideCharToMultiByte(CP_UTF8, 0, WStr, -1, NULL, 0, NULL, NULL);

		// Create a string from an empty buffer, with NumCharsIncludingNull characters reserved
		std::string str(static_cast<size_t>(NumCharsIncludingNull), 0);

		::WideCharToMultiByte(CP_UTF8, 0, WStr, -1, str.data(), NumCharsIncludingNull, NULL, NULL);

		return str;
	}
	else
	{
		return "";
	}
}

_Use_decl_annotations_ int WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nShowCmd)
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
		return EXIT_FAILURE;
	}

	std::vector<std::string> args_list(argc);
	for (std::size_t i{ 0 }; i < argc; i++)
	{
		args_list.emplace_back(WCharStrToString(argv[i]));
	}

	// When the function succeeds, the value is NULL
	if (::LocalFree(argv) != NULL)
	{
		// TODO : log error from GetLastError
		return EXIT_FAILURE;
	}

	Earendil::App::CommandLine command_line{args_list};
	Earendil::App::WindowsApplication app{ command_line, hInstance};

	app.Run();

	return app.GetExitCode();
}