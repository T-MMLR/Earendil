#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_WINDOW_MANAGEMENT_H
#define EARENDIL_CORE_GRAPHICS_WINDOW_MANAGEMENT_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <graphics/DisplayMode.h> // ScreenMode

#include <cstddef> // std::size_t
#include <cstdint> // std::uint8_t
#include <string> // std::string
#include <optional> // std::optional
#include <memory> // std::shared_ptr
#include <utility> // std::pair

namespace Earendil::App
{
	class IPlatformApplication;
}

namespace Earendil::Graphics
{
	/**
	 * \brief Opaque type for a platform-specific handle to a window.
	 * On windows this is a HWND.
	 */
	using WindowHandle = void *;

	/**
	 * Initialization parameters of an IPlatformWindow instance.
	 */
	struct WindowInitialSettings
	{
	public:
		/**
		 * Window title. Optional.
		 * If not provided, each platform implementation is free to provide a default title
		 * or leave it blank if supported by the OS.
		 */
		std::optional<std::string> Title{};
		std::size_t Width{ 1920 };
		std::size_t Height{ 1080 };

		bool ShowOnCreate{ true };
		ScreenMode InitialScreenMode{ ScreenMode::WINDOWED };

		// Style options
		bool HasWindowedBorders{ true };
		bool HasWindowedTitle{ true };
		bool HasTransparency{ true };
		bool IsTopmost{ false };
	};

	enum class WindowAlertAttention : std::uint8_t
	{
		ONCE,
		UNTIL_FOCUSED,
		CONTINUOUS_START,
		CONTINUOUS_END
	};

	/**
	 * @brief Each platform has to provide a definition for this. It defines the low-level window managed by the OS.
	 * 
	 * Window coordinate system follows Windows.
	 * 
	 * Windows :
	 * - Pixel units
	 * - x : width and y : height
	 * - x : increase from left to right
	 * - y : increase from top to bottom (downwards)
	 * - (0, 0) is the upper left corner
	 * 
	 * Qt :
	 * - Same as Windows
	 * 
	 * 
	 * See FGenericWindow from UnrealEngine
	 * See QWindow from Qt
	 */
	class IPlatformWindow
	{
	public:
		EARENDIL_API virtual void Close() = 0;
		/**
		 * @return true for a valid, non closed window, false otherwise.
		 * Calling Close should make this method return false afterwards.
		 * 
		 * Win32 equivalent : ::IsWindow(HWND)
		 */
		[[nodiscard]] EARENDIL_API virtual bool IsValid() const = 0;

		// TODO : add a IntPoint2D type
		EARENDIL_API virtual void SetWindowPosition(std::size_t X, std::size_t Y) = 0;
		EARENDIL_API virtual void SetWindowSize(std::size_t Width, std::size_t Height) = 0;
		EARENDIL_API virtual void SetWindowSizeAndPosition(std::size_t X, std::size_t Y, std::size_t Width, std::size_t Height) = 0;
		[[nodiscard]] EARENDIL_API virtual std::pair<std::size_t, std::size_t> GetWindowPosition() const = 0;
		[[nodiscard]] EARENDIL_API virtual std::pair<std::size_t, std::size_t> GetWindowSize() const = 0;


		/**
		 * Bring a window to front, if other applications' windows are overlapping.
		 * 
		 * Windows : ShowWindow
		 */
		EARENDIL_API virtual void SetToFront() = 0;

		/**
		 * Changes window style to match expected screen mode.
		 * Calling GetScreenMode afterwards should match NewScreenMode if succeeded.
		 * 
		 * Use ResizeWindow to control if the window should be resized or just gets its style changed.
		 */
		EARENDIL_API virtual void SetScreenMode(ScreenMode NewScreenMode, bool ResizeWindow) = 0;
		[[nodiscard]] EARENDIL_API virtual ScreenMode GetScreenMode() const = 0;
		[[nodiscard]] EARENDIL_API virtual bool IsCurrentlyChangingScreenMode() const = 0;

		EARENDIL_API virtual void SetTitle(const std::string& NewTitle) = 0;

		[[nodiscard]] EARENDIL_API virtual WindowHandle GetWindowHandle() const = 0;

		[[nodiscard]] EARENDIL_API virtual bool IsVisible() const = 0;
		EARENDIL_API virtual void SetVisible(bool Visible) = 0;
		EARENDIL_API virtual void AlertDrawAttention(WindowAlertAttention Alert) = 0;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_WINDOW_MANAGEMENT_H