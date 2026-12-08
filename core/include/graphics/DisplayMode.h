#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_DISPLAY_MODE_H
#define EARENDIL_CORE_GRAPHICS_DISPLAY_MODE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Asserts.h> // ASSERT
#include <graphics/ResourceFormat.h> // ResourceFormat

#include <cstdint> // uint32_t, uint8_t
#include <utility> // std::pair
#include <string> // std::string

namespace Earendil::Graphics
{
	/**
	 * @brief A refresh rate is expressed as a fraction.
	 * The first element is the numerator while the second is the denominator (which isn't allowed to be zero).
	 */
	using RefreshRate = std::pair<std::uint32_t, std::uint32_t>;

	/**
	 * @brief Convert a RefreshRate fraction/rational to a float value, which is usually in Hertz (Hz).
	 * If the denominator is 0, this function returns 0.0f.
	 * @param Value The RefreshRate to convert to float.
	 * @return The float result of the fraction (using a floating point division) or 0.0f if the denominator is 0.
	 */
	[[nodiscard]] constexpr float RefreshRateToFloat(const RefreshRate& Value) noexcept
	{
		// Handle division by 0
		if (Value.second == 0)
		{
			return 0.0f;
		}

		return Value.first / static_cast<float>(Value.second);
	}

	[[nodiscard]] EARENDIL_API std::string RefreshRateToString(const RefreshRate& Value, bool IncludeHertzUnit) noexcept;

	/**
	 * @brief Drawing mode of raster images of the physical display output.
	 * By default, use ScanlineMode::UNKNOWN, which is guaranteed to be supported.
	 * 
	 * D3D DXGI : DXGI_MODE_SCANLINE_ORDER
	 */
	enum class ScanlineMode
	{
		/**
		 * @brief Unknown or unspecified mode. This is the best option and should be used by default.
		 * 
		 * D3D DXGI : DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED
		 */
		UNKNOWN,
		/**
		 * @brief Regular scanline method : from first to last, progressively (like top to bottom).
		 * 
		 * D3D DXGI : DXGI_MODE_SCANLINE_ORDER_PROGRESSIVE
		 */
		PROGRESSIVE,
		/**
		 * @brief Odd-numbered lines first.
		 * 
		 * D3D DXGI : DXGI_MODE_SCANLINE_ORDER_UPPER_FIELD_FIRST
		 */
		INTERLACED_UPPER_FIRST,
		/**
		 * @brief Even-numbered lines first.
		 * 
		 * D3D DXGI : DXGI_MODE_SCANLINE_ORDER_LOWER_FIELD_FIRST
		 */
		INTERLACED_LOWER_FIRST,
	};

	/**
	 * @brief Swapchain fullscreen or windowed output display mode.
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
	 * Class invariants :
	 * - MaxCornerX >= MinCornerX
	 * - MaxCornerY >= MinCornerY
	 * 
	 * Values are stored using 32 bits signed integers.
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

	/**
	 * @brief Enum of HDR signaling standards.
	 * Most HDR compliant displays are also WCG.
	 * 
	 * 
	 * NVAPI : NV_HDR_MODE
	 * AMD AGS : AGSDisplaySettings::Mode (https://gpuopen-librariesandsdks.github.io/ags/struct_a_g_s_display_settings.html#a80d1b0830308e0b1af6cee09da1dc1f1abc20445bb63263a71e2fd6e315f05890)
	 */
	enum class HDRStandard
	{
		/**
		 * @brief SDR
		 * NVAPI : NV_HDR_MODE_OFF and obsolete NV_HDR_MODE_SDR
		 * AMD AGS : Mode_SDR
		 */
		SDR,
		/**
		 * @brief HDR10 (EOTF = ST2084 PQ, Bit depth = 10 bits, Color primaries = BT.2020)
		 * NVAPI : NV_HDR_MODE_UHDA (UHDA = UHD Alliance HDR)
		 *         Takes scRGB input (also called CCCS, float16 linear, scRGB primaries, white point luminance = 80nits) and outputs UHDA HDR = HDR10 ST2084 PQ, 10000 nits, Rec.2020 color primaries.
		 *         Switches the display to PQ + Rec.2020, and sets the appropriate metadata.
		 *		   On Windows, when HDR10 is enabled, this is generally what will be returned by NvAPI_Disp_HdrColorControl (GET).
		 * AMD AGS : Mode_HDR10_scRGB (requires a float16 input)
		 */
		HDR10,
		/**
		 * @brief
		 * NVAPI : NV_HDR_MODE_UHDA_PASSTHROUGH (UHDA = UHD Alliance HDR)
		 *         Takes HDR10 input (10 bits per channel) and displays it unmodified, without any metadata, into UHDA HDR signal (ST2084 PQ + Rec.2020).
		 *         No conversion performed, source is assumed to be in HDR10.
		 * AMD AGS : Mode_HDR10_PQ (requires R10G10B10A2 UNORM input)
		 */
		HDR10_RAW_PASSTHROUGH,
		/**
		 * @brief Unsupported on Windows
		 * 
		 * See : https://forums.developer.nvidia.com/t/does-the-5000-series-support-hdr10-metadata-transmission/342707/3
		 */
		HDR10_PLUS,
		/**
		 * @brief Supported on Windows
		 */
		HDR10_PLUS_GAMING,
		/**
		 * @brief DolbyVision is only supported for video playback on Windows 11, not for D3D apps.
		 * NVAPI : NV_HDR_MODE_DOLBY_VISION (experimental)
		 *         Takes DolbyVision encoded input (12 bits per channel, YCbCr 4:2:2 oacked into R8G8B8 format).
		 *         Outputs DolbyVision encoded
		 * AMD AGS : Mode_DolbyVision
		 *           Takes DolbyVision encoded input (requiring R8G8B8A8 UNORM input).
		 */
		DOLBY_VISION,
		/**
		 * @brief AMD exclusive. Freesync HDR is not a signaling mode, it is just a certification. It relies on HDR10
		 * AMD AGS : Mode_FreesyncHDR_scRGB (float16 linear input, scRGB primaries, white point luminance = 80nits)
		 * AMD AGS : Mode_FreesyncHDR_Gamma22 (R10G10B10A2 UNORM input, gamma 2.2 encoded)
		 */
		FREESYNC_HDR,
		/**
		 * @brief Special mode that indicates that an unknown HDR mode is supported by the display.
		 * For setter methods, this tells the graphics API to select the best supported HDR signaling mode.
		 */
		ANY_HDR,
	};

	[[nodiscard]] constexpr bool IsHDRStandardHDR(HDRStandard HDRMode) noexcept
	{
		switch (HDRMode)
		{
		case HDRStandard::SDR:
			return false;
		default:
			return true;
		}
	}

	enum class HDRStandardMonitorSupport
	{
		SUPPORTED,
		UNSUPPORTED_DISABLED_BY_OS,
		UNSUPPORTED_BY_OS,
		UNSUPPORTED_MONITOR
	};

	/**
	 * If the displayed content's metadata doesn't match the diplay's space, tonemapping needs to be performed.
	 * This enum indicates whether the tonemapping is automatically performed by the GPU hardware or if it is
	 * the application's developper responsibility to perform the tonemapping in the rendering pipeline.
	 * 
	 * Ideally, you want your rendering pipeline to output the same color space as the display's color space, so that no GPU tonemapping is performed.
	 * See HGIG reccommendations for HDR10.
	 */
	enum class DisplayTonemappingSide
	{
		// This is the most performant option but requires manual implementation
        MANUAL_APP,
		// This is the less cumbersome option, but may introduce more latency
		AUTOMATIC_GPU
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


