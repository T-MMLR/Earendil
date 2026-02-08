#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_IGRAPHICS_OUTPUT_DEVICE_H
#define EARENDIL_CORE_GRAPHICS_IGRAPHICS_OUTPUT_DEVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Result.h> // Result
#include <graphics/DisplayMode.h> // MonitorRotation, MonitorHandle, DisplayMode
#include <graphics/ResourceFormat.h> // ResourceFormat
#include <graphics/ColorSpace.h> // ColorSpace, DisplayColorProperties
#include <string> // std::string
#include <optional> // std::optional, std::nullopt
#include <vector> // std::vector



namespace Earendil::Graphics
{
	/**
	 * See : https://learn.microsoft.com/en-us/uwp/api/windows.graphics.display.displayinformation?view=winrt-26100
	 */
	struct GraphicsOutputDisplayInfo
	{
	public:
		/**
		 * @brief Color space hint.
		 * Actual monitor primaries and brightness ranges can differ from this theoretical color space.
		 */
		ColorSpace ClosestDisplayColorSpace;
		/**
		 * @brief Monitor rotation.
		 */
		MonitorRotation DisplayRotation;
		std::uint32_t DisplayHeight;
		std::uint32_t DisplayWidth;
		float RedPrimary[2];
		float GreenPrimary[2];
		float BluePrimary[2];
		float WhitePoint[2];
		float MinDisplayLuminanceNits;
		float MaxDisplayLuminanceNits;
		float WhiteLevelLuminanceNits;
	};

	class EARENDIL_API IGraphicsOutputDevice
	{
	public:
		virtual ~IGraphicsOutputDevice() = default;
		[[nodiscard]] virtual std::string GetName() const = 0;
		// Rreturn std::optional, in case IsCurrentlyActive is false
		[[nodiscard]] virtual std::optional<Earendil::Graphics::DesktopRect> GetDesktopRect() const = 0;
		[[nodiscard]] virtual MonitorHandle GetConnectedMonitor() const = 0;
		[[nodiscard]] virtual MonitorRotation GetMonitorRotation() const = 0;
		virtual void WaitForVBlank() const = 0;
		/**
		 * @brief Whether the output device supports hardware accelerated compositing of several layers of content (overlay, cursor, primary...),
		 * without doing the blending of the framebuffers in software.
		 * This is not mandatory for a swapchain created with SwapChainCreationFlags::OVERLAY, but recommended for performance reasons.
		 * D3D : If this returns false, avoid creating swap chains with DXGI_SWAP_CHAIN_FLAG_FOREGROUND_LAYER flag.
		 * Often called "Multiplane Overlay"
		 * See : https://learn.microsoft.com/en-us/windows-hardware/drivers/display/multiplane-overlay-support
		 * See : https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_3/nf-dxgi1_3-idxgioutput2-supportsoverlays
		 * See : https://www.kernel.org/doc/html/next/gpu/amdgpu/display/mpo-overview.html
		 * @param QueryFormat An optional specific format to test. Otherwise, if not provided it will just check general hardware MPO support.
		 * @return true if multiplane composition/overlays is supported, false otherwise.
		 */
		[[nodiscard]] virtual bool SupportsHardwareMultiplaneOverlayComposition(std::optional<ResourceFormat> QueryFormat = std::nullopt) const = 0;
		/**
		 * @brief If this is true, the output device is connected to the desktop and turned on.
		 * If false, it maybe in standby mode, turned off, or set inactive by the OS.
		 * @return true if the output device is currently connected and active.
		 */
		[[nodiscard]] virtual bool IsCurrentlyActive() const = 0;
		[[nodiscard]] bool IsValidForDisplay() const noexcept { return GetConnectedMonitor() != nullptr && IsCurrentlyActive(); }
		/**
		 * This is usually a slow call for graphics APIs, this is the responsibility of the implementation to cache the results.
		 * Some display modes might have Height == 0 and Width == 0 (calling GetAspectRatio is invalid) or invalid refresh rate. This can happend :
		 * - When the driver just wants to signal support of the format but doesn't provide any appropriate resolutions
		 * 
	 	 * D3D : IDXGIOutput::GetDisplayModeList, IDXGIOutput1::GetDisplayModeList1
		 * 
		 * @return 
		 */
		[[nodiscard]] virtual std::vector<Earendil::Graphics::DisplayMode> GetSupportedDisplayModes(ResourceFormat Format) const = 0;
		[[nodiscard]] virtual Earendil::Result<Earendil::Graphics::DisplayMode, std::string> GetMatchingSupportedMode(const Earendil::Graphics::DisplayMode& Mode) const = 0;
		[[nodiscard]] virtual Earendil::Result<Earendil::Graphics::DisplayMode, std::string> GetBestSupportedDisplayMode(ResourceFormat Format) const = 0;
		[[nodiscard]] virtual Earendil::Graphics::DisplayColorProperties GetDisplayColorProperties() const = 0;
		[[nodiscard]] virtual bool IsHDRDisplaySupported() const = 0;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_IGRAPHICS_OUTPUT_DEVICE_H