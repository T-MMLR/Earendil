#pragma once

#ifndef EARENDIL_GRAPHICS_WINDOW_WINDOWS_H
#define EARENDIL_GRAPHICS_WINDOW_WINDOWS_H

#include <graphics/IPlatformWindow.h>

#include <optional> // std::optional

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif // NOMINMAX

#include <windows.h> // HWND

namespace Earendil::Graphics
{
	class WindowWindows final : public IPlatformWindow
	{
	public:
		[[nodiscard]] EARENDIL_API explicit WindowWindows(const WindowInitialSettings& Desc, ::LPCSTR WindowClassName, Earendil::App::IPlatformApplication& OwningApp);
		[[nodiscard]] EARENDIL_API explicit WindowWindows(WindowHandle ExternalWindowHandle, Earendil::App::IPlatformApplication& OwningApp);

		EARENDIL_API virtual void Close() override;
		[[nodiscard]] EARENDIL_API virtual bool IsValid() const override;

		EARENDIL_API virtual void SetWindowPosition(std::size_t X, std::size_t Y) override;
		EARENDIL_API virtual void SetWindowSize(std::size_t Width, std::size_t Height) override;
		EARENDIL_API virtual void SetWindowSizeAndPosition(std::size_t X, std::size_t Y, std::size_t Width, std::size_t Height) override;
		[[nodiscard]] EARENDIL_API virtual std::pair<std::size_t, std::size_t> GetWindowPosition() const override;
		[[nodiscard]] EARENDIL_API virtual std::pair<std::size_t, std::size_t> GetWindowSize() const override;

		/**
		 * Bring a window to front, if other applications' windows are overlapping.
		 *
		 * Windows : ShowWindow
		 */
		EARENDIL_API virtual void SetToFront() override;

		EARENDIL_API virtual void SetScreenMode(ScreenMode NewScreenMode, bool ResizeWindow) override;
		[[nodiscard]] EARENDIL_API virtual ScreenMode GetScreenMode() const override;
		[[nodiscard]] EARENDIL_API virtual bool IsCurrentlyChangingScreenMode() const override;

		EARENDIL_API virtual void SetTitle(const std::string& NewTitle) override;

		[[nodiscard]] EARENDIL_API virtual WindowHandle GetWindowHandle() const override;

		[[nodiscard]] EARENDIL_API virtual bool IsVisible() const override;
		EARENDIL_API virtual void SetVisible(bool Visible) override;
		EARENDIL_API virtual void AlertDrawAttention(WindowAlertAttention Alert) override;

	private:
		// Only useful for fullscreen bordeless windowed, for fullscreen exclusive DWM is bypassed
		void SetFullscreenBorderless(std::optional<MonitorHandle> RestrictedMonitor);
		void RestoreWindowed();

		// Called once in constructor
		static constexpr ::DWORD GetFullscreenBorderlessStyle(const WindowInitialSettings& Desc)
		{
			return WS_POPUP | (Desc.IsTopmost ? WS_EX_TOPMOST : 0);
		}


		static constexpr ::DWORD GetWindowedStyle(const WindowInitialSettings& Desc)
		{
			// See : https://learn.microsoft.com/en-us/windows/win32/winmsg/window-styles
			// See : https://learn.microsoft.com/en-us/windows/win32/winmsg/extended-window-styles?redirectedfrom=MSDN


			// For CreateWindowEx : WS_EX_APPWINDOW
			::DWORD style{ WS_OVERLAPPEDWINDOW | WS_CAPTION };

			if (!Desc.HasWindowedBorders)
			{
				// Thin visual border
				style &= ~WS_BORDER;
				// Resize handles border
				style &= ~WS_THICKFRAME;
			}

			if (!Desc.HasWindowedTitle)
			{
				style &= ~WS_CAPTION;
			}

			/*if (Desc.HasTransparency)
			{
				// A layered window supports optimized blending effects, animations and window shapes
				style |= WS_EX_LAYERED;
			}*/

			if (Desc.IsTopmost)
			{
				style |= WS_EX_TOPMOST;
			}

			return style;
		}

		::RECT GetWantedWindowRect(ScreenMode NewScreenMode, ::RECT WindowedClientRect, std::optional<MonitorHandle> FullscreenRestrictedMonitor);


		::DWORD GetWindowStyle(ScreenMode Mode) const;
		::DWORD GetCurrentWindowStyle() const;

	private:
		::HWND WindowsHwnd{};
		bool IsExternalWindow{ false };
		Earendil::App::IPlatformApplication& OwningApplication;

		// Fullscreen <-> windowed styles. Initialized once in constructor.
		::DWORD WindowedStyle;
		::DWORD FullscreenBorderlessWindowedStyle;

		// Pixel units, window coordinate system
		::LONG WindowedXPos;
		::LONG WindowedYPos;
		::LONG WindowedWidth;
		::LONG WindowedHeight;

		ScreenMode CurrentScreenMode;
		bool IsChangingScreenMode{ false };
	};
}

#endif // EARENDIL_GRAPHICS_WINDOW_WINDOWS_H