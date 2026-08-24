#pragma once

#ifndef EARENDIL_GRAPHICS_WINDOW_SERVICE_WINDOWS_H
#define EARENDIL_GRAPHICS_WINDOW_SERVICE_WINDOWS_H

#include <graphics/IWindowService.h>

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif // NOMINMAX

#include <windows.h> // HINSTANCE, WPARAM, LPARAM, LRESULT, HWND

namespace Earendil::App
{
	class WindowsApplication;
}

namespace Earendil::Graphics
{
	class WindowService_Windows final : public IWindowService
	{
	public:
		WindowService_Windows(Earendil::App::WindowsApplication& App);
		// UnregisterClass
		~WindowService_Windows() override;

	protected:
		[[nodiscard]] EARENDIL_API virtual std::shared_ptr<Earendil::Graphics::IPlatformWindow> MakeWindow(const Earendil::Graphics::WindowInitialSettings& Desc) override;
		[[nodiscard]] EARENDIL_API virtual std::shared_ptr<Earendil::Graphics::IPlatformWindow> MakeExternalWindow(Earendil::Graphics::WindowHandle Window) override;

	private:
		Earendil::App::WindowsApplication& OwningApp;

		// Used in WNDCLASSEX
		static inline ::LPCSTR WINDOWS_WINDOW_CLASS_NAME{ "EarendilWindowsClass" };
	};
}

#endif // EARENDIL_GRAPHICS_WINDOW_SERVICE_WINDOWS_H