#pragma once

#ifndef EARENDIL_COMMON_WINDOW_WINDOWS_H
#define EARENDIL_COMMON_WINDOW_WINDOWS_H

#include <graphics/IPlatformWindow.h>

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#include <windows.h> // HWND

namespace Earendil::Graphics
{
	class WindowWindows final : public IPlatformWindow
	{
	public:
		[[nodiscard]] EARENDIL_API explicit WindowWindows(const WindowInitialSettings& Desc, ::LPCSTR WindowClassName, Earendil::App::IPlatformApplication& OwningApp);
		[[nodiscard]] EARENDIL_API explicit WindowWindows(WindowHandle ExternalWindowHandle, Earendil::App::IPlatformApplication& OwningApp);

		EARENDIL_API virtual void Deinitialize() override;

		EARENDIL_API virtual void SetWindowPosition(std::size_t X, std::size_t Y) override;
		EARENDIL_API virtual void SetWindowSize(std::size_t Width, std::size_t Height) override;
		EARENDIL_API virtual void SetWindowSizeAndPosition(std::size_t X, std::size_t Y, std::size_t Width, std::size_t Height) override;

		/**
		 * Bring a window to front, if other applications' windows are overlapping.
		 *
		 * Windows : ShowWindow
		 */
		EARENDIL_API virtual void SetToFront() override;

		EARENDIL_API virtual void SetScreenMode(ScreenMode NewScreenMode) override;
		EARENDIL_API virtual ScreenMode GetScreenMode() const override;

		EARENDIL_API virtual void SetTitle(const std::string& NewTitle) override;

		EARENDIL_API virtual WindowHandle GetWindowHandle() const override;

		[[nodiscard]] EARENDIL_API virtual bool IsVisible() const override;
		EARENDIL_API virtual void SetVisible(bool Visible) override;

	private:
		void SetFullscreenBorderless();
		void RestoreWindowed();

		static constexpr ::DWORD GetFullscreenBorderlessStyle()
		{
			return WS_POPUP;
		}

		static constexpr ::DWORD GetWindowedStyle()
		{
			return WS_OVERLAPPEDWINDOW;
		}

		static constexpr ::DWORD GetStyle(ScreenMode Mode)
		{
			switch (Mode)
			{
			case ScreenMode::FULLSCREEN:
				return GetFullscreenBorderlessStyle();
			case ScreenMode::FULLSCREEN_EXCLUSIVE:
				return GetFullscreenBorderlessStyle();
			case ScreenMode::WINDOWED:
				return GetWindowedStyle();
			default:
				UNREACHEABLE();
				return 0;
			}
		}

	private:
		::HWND WindowsHwnd{};
		bool IsExternalWindow{ false };
		Earendil::App::IPlatformApplication& OwningApplication;

		// Fullscreen <-> windowed restore data
		::DWORD WindowedStyle;
		ScreenMode CurrentScreenMode;
	};
}

#endif // EARENDIL_COMMON_WINDOW_WINDOWS_H