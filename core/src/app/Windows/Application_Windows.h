#pragma once

#ifndef EARENDIL_APP_WINDOWS_APPLICATION_WINDOWS_H
#define EARENDIL_APP_WINDOWS_APPLICATION_WINDOWS_H

#include <app/IApplication.h>

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#include <windows.h> // HINSTANCE

#include <cstdlib> // EXIT_SUCCESSS

namespace Earendil::App
{
	class EARENDIL_API WindowsApplication final : public Earendil::App::IApplication
	{
	public:
		WindowsApplication(const CommandLine &CommandLineArguments, HINSTANCE AppHandle);

		// Inherited via IApplication
		void Run() override;

		[[nodiscard]] HINSTANCE GetApplicationHandle() const;
		[[nodiscard]] int GetExitCode() const;

	private:
		LRESULT CALLBACK WindowProcedure(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

	private:
		HINSTANCE CurrentApplicationHandle{ NULL };
		int ExitCode{ EXIT_SUCCESS };
	};
}

#endif // EARENDIL_APP_WINDOWS_APPLICATION_WINDOWS_H