#pragma once

#ifndef EARENDIL_APP_APPLICATION_WINDOWS_H
#define EARENDIL_APP_APPLICATION_WINDOWS_H

#include <app/IPlatformApplication.h> // IPlatformApplication
#include <common/Result.h> // Result
#include <app/ApplicationLoop.h> // ApplicationLoop

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#include <windows.h> // HINSTANCE, WPARAM, LPARAM, LRESULT, HWND, LPCSTR

#include <cstdlib> // EXIT_SUCCESS
#include <string> // std::string

namespace Earendil::Graphics
{
	class WindowService_Windows;
}

namespace Earendil::App
{
	/**
	 * @brief WindowsApplication is a platform-specific (Windows) implementation of IPlatformApplication.
	 * It handles low-level initialization, and creating the ApplicationLoop.
	 * 
	 * TODO : rename to ApplicationWindows
	 */
	class WindowsApplication final : public IPlatformApplication
	{
		friend Earendil::Graphics::WindowService_Windows;

	public:
		EARENDIL_API WindowsApplication(const CommandLine &CommandLineArguments, ::HINSTANCE AppHandle);

		// Inherited via IApplication
		EARENDIL_API void Run() override;
		EARENDIL_API void RequestTermination(int ExitCode, bool Instant = false) override;
		[[nodiscard]] EARENDIL_API Earendil::Graphics::WindowHandle GetWindowHandle() const override;

		[[nodiscard]] EARENDIL_API ::HINSTANCE GetApplicationHandle() const;
		[[nodiscard]] EARENDIL_API int GetExitCode() const;

		[[nodiscard]] EARENDIL_API static WindowsApplication CreateWindowsApplications(::HINSTANCE AppHandle);

		[[nodiscard]] EARENDIL_API static Earendil::App::WindowResizeType Win32ResizingParamToResizeType(::WPARAM wParam);

	protected:
		[[nodiscard]] EARENDIL_API virtual std::shared_ptr<Earendil::Graphics::IPlatformWindow> PlatformMakeWindow(const Earendil::Graphics::WindowInitialSettings& Desc) override;
		[[nodiscard]] EARENDIL_API virtual std::shared_ptr<Earendil::Graphics::IPlatformWindow> PlatformMakeExternalWindow(Earendil::Graphics::WindowHandle Window) override;

	private:
		static void DeclareDeviceRemovalSupport();
		static ::LRESULT CALLBACK WindowProcedure(::HWND hwnd, ::UINT uMsg, ::WPARAM wParam, ::LPARAM lParam);

	private:
		::HINSTANCE CurrentApplicationHandle{ NULL };
		int ExitCode{ EXIT_SUCCESS };
		ApplicationLoop AppLoop;
		::HWND WindowHwnd{ NULL };

	public:
		// Used in WNDCLASSEX
		static inline ::LPCSTR WINDOWS_WINDOW_CLASS_NAME{ "Earendil" };
		static inline const char *const WINDOWS_LOGGER{ "WindowsLog" };
	};
}

#endif // EARENDIL_APP_APPLICATION_WINDOWS_H