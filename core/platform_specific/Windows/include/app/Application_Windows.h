#pragma once

#ifndef EARENDIL_APP_APPLICATION_WINDOWS_H
#define EARENDIL_APP_APPLICATION_WINDOWS_H

#include <app/IApplication.h>
#include <common/Result.h> // Result
#include <app/ApplicationLoop.h> // ApplicationLoop

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#include <windows.h> // HINSTANCE

#include <cstdlib> // EXIT_SUCCESS
#include <string> // std::string

namespace Earendil::App
{

	class WindowsApplication final : public Earendil::App::IApplication
	{
	public:
		EARENDIL_API WindowsApplication(const CommandLine &CommandLineArguments, HINSTANCE AppHandle);
		EARENDIL_API WindowsApplication(WindowsApplication &) = delete;
		EARENDIL_API WindowsApplication(WindowsApplication &&) = default;

		// Inherited via IApplication
		EARENDIL_API void Run() override;
		[[nodiscard]] EARENDIL_API WindowHandle GetWindowHandle() const override;

		[[nodiscard]] EARENDIL_API HINSTANCE GetApplicationHandle() const;
		[[nodiscard]] EARENDIL_API int GetExitCode() const;

		[[nodiscard]] EARENDIL_API static WindowsApplication CreateWindowsApplications(HINSTANCE AppHandle);

		[[nodiscard]] EARENDIL_API static Earendil::App::WindowResizeType Win32ResizingParamToResizeType(WPARAM wParam);
	private:
		static LRESULT CALLBACK WindowProcedure(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

	private:
		HINSTANCE CurrentApplicationHandle{ NULL };
		int ExitCode{ EXIT_SUCCESS };
		ApplicationLoop AppLoop;
		HWND WindowHwnd{ NULL };

	};
}

#endif // EARENDIL_APP_APPLICATION_WINDOWS_H