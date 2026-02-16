#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_DISPLAY_MODE_H
#define EARENDIL_CORE_GRAPHICS_DISPLAY_MODE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Asserts.h> // ASSERT
#include <graphics/ResourceFormat.h> // ResourceFormat

#include <cstdint> // uint32_t, uint8_t
#include <utility> // std::pair

namespace Earendil::Graphics
{
	using RefreshRate = std::pair<std::uint32_t, std::uint32_t>;

	enum class ScanlineMode
	{
		UNKNOWN,
		PROGRESSIVE,
		/**
		 * @brief Odd-numbered lines.
		 */
		INTERLACED_UPPER_FIRST,
		/**
		 * @brief Even-numbered lines.
		 */
		INTERLACED_LOWER_FIRST,
	};

	/**
	 * @brief Swapchain fullscreen or windowed mode.
	 */
	enum class ScreenMode
	{
		/**
		 * The most optimized fullscreen display mode available. It might be fullscreen exclusive or borderless windowed.
		 * Recommended value for setting fullscreen.
		 */
		FULLSCREEN,
		/**
		 * Fullscreen exclusive, will usually be optimized by bypassing the OS's display system (windows : DWM) and outputting directly to the monitor.
		 * Modern OSes generally perform the same kind of optimizations with borderless fullscreen windows.
		 * Use with care.
		 * Abbreviation : FSE.
		 */
		FULLSCREEN_EXCLUSIVE,
		/**
		 * Windowed mode, might not cover the entirety of the screen.
		 */
		WINDOWED
	};

	/**
	 * @brief Clockwise image rotation on monitor.
	 * Maps to DXGI_MODE_ROTATION for DirectX and VkSurfaceTransformFlagBitsKHR for Vulkan for example.
	 */
	enum class MonitorRotation
	{
		ROTATION_IDENTITY,
		ROTATION_90_DEG_CLOCKWISE,
		ROTATION_180_DEG_CLOCKWISE,
		ROTATION_270_DEG_CLOCKWISE
	};

	/**
	 * @brief In platform-specific units, which might depend on DPI.
	 * 
	 * Windows : https://learn.microsoft.com/en-us/windows/win32/gdi/window-coordinate-system
	 * Corresponding type : RECT
	 * Origin is (0, 0), and is in the upper left corner
	 */
	struct DesktopRect
	{
	public:
		std::int32_t MinCornerX, MinCornerY, MaxCornerX, MaxCornerY;

		[[nodiscard]] constexpr std::int32_t GetWidth() const
		{
			ASSERT(MaxCornerX >= MinCornerX);
			return MaxCornerX - MinCornerX;
		}

		[[nodiscard]] constexpr std::int32_t GetHeight() const
		{
			ASSERT(MaxCornerY >= MinCornerY);
			return MaxCornerY - MinCornerY;
		}

		[[nodiscard]] constexpr std::int32_t GetArea() const
		{
			return GetWidth() * GetHeight();
		}
	};

	using MonitorHandle = void *;

	/**
	 * @brief POD representing an IGraphicsOutputDevice supported fullscreen display mode.
	 * Corresponding DXGI struct : DXGI_MODE_DESC.
	 * Vulkan : VkDisplayModeParametersKHR with VK_KHR_display extension
	 */
	struct EARENDIL_API DisplayMode final
	{
	public:
		/**
		 * @brief Resolution width, in pixels.
		 */
		std::uint32_t Width{ 0u };
		/**
		 * @brief Resolution height, in pixels.
		 */
		std::uint32_t Height{ 0u };

		ScanlineMode Scanline{ ScanlineMode::UNKNOWN };

		/**
		 * Check validity with IsRefreshRateValid.
		 */
		RefreshRate RefreshRateRational{ 0u, 0u };

		/**
		 * D3D only supports UNORM.
		 * 
		 * Must have ResourceFormatUsageFlags::DISPLAYABLE flag.
		 */
		ResourceFormat Format{};

		// TODO : add scaling and rename SwapChainScalingMode to DisplayScaling mode

		[[nodiscard]] constexpr bool IsResolutionValid() const noexcept
		{
			return Height > 0 && Width > 0;
		}

		[[nodiscard]] constexpr float GetAspectRatio() const noexcept
		{
			ASSERT(IsResolutionValid());

			// Safe case
			if (Height == 0)
			{
				return 0.0f;
			}
			return static_cast<float>(Width) / static_cast<float>(Height);
		}

		[[nodiscard]] constexpr bool IsRefreshRateValid() const noexcept
		{
			return RefreshRateRational.second > 0 && RefreshRateRational.first > 0;
		}

		[[nodiscard]] constexpr float GetRefreshRateRatio() const noexcept
		{
			ASSERT(IsRefreshRateValid());
			return static_cast<float>(RefreshRateRational.first) / static_cast<float>(RefreshRateRational.second);
		}

		[[nodiscard]] constexpr bool IsCompatible(const DisplayMode& Other) const noexcept
		{
			if (&Other == this)
			{
				return true;
			}

			const bool resolutions_compatible{ (Width == Other.Width && Height == Other.Height) || !IsResolutionValid() || !Other.IsResolutionValid() };

			// Compare everything except RefreshRateRational
			return resolutions_compatible && Scanline == Other.Scanline && Format == Other.Format;
		}
	};
}

#endif // EARENDIL_CORE_GRAPHICS_DISPLAY_MODE_H


