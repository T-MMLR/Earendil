#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_IGRAPHICS_OUTPUT_DEVICE_H
#define EARENDIL_CORE_GRAPHICS_IGRAPHICS_OUTPUT_DEVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Result.h> // Result
#include <graphics/DisplayMode.h> // MonitorRotation, MonitorHandle, DisplayMode, RefreshRate, HDRStandard
#include <graphics/ResourceFormat.h> // ResourceFormat
#include <graphics/ColorSpace.h> // ColorSpace, DisplayColorProperties
#include <string> // std::string
#include <optional> // std::optional, std::nullopt
#include <vector> // std::vector



namespace Earendil::Graphics
{
	class EARENDIL_API IGraphicsOutputDevice
	{
	public:
		virtual ~IGraphicsOutputDevice() = default;
		/**
		 * @brief Gets the user friendly name of the output device, usually the name and model of the monitor.
		 * This can be displayed on the front-end to the user. Not gauranteed by the system to be unique.
		 * @return The user friendly name of the display.
		 */
		[[nodiscard]] virtual std::string GetName() const = 0;
		/**
		 * @brief On Windows this is the logical display path, like \\.\DISPLAY1
		 * @return 
		 */
		[[nodiscard]] virtual std::string GetUniqueId() const = 0;


		// Rreturn std::optional, in case IsCurrentlyActive is false
		[[nodiscard]] virtual std::optional<Earendil::Graphics::DesktopRect> GetDesktopRect() const = 0;
		/**
		 * @brief If this is true, the output device is connected to the desktop and turned on.
		 * If false, it maybe in standby mode, turned off, or set inactive by the OS.
		 * @return true if the output device is currently connected and active.
		 */
		[[nodiscard]] virtual bool IsCurrentlyActive() const = 0;
		[[nodiscard]] virtual MonitorHandle GetConnectedMonitor() const = 0;
		[[nodiscard]] bool CanDisplay() const noexcept { return GetConnectedMonitor() != nullptr && IsCurrentlyActive(); }
		[[nodiscard]] virtual MonitorRotation GetMonitorRotation() const = 0;
		virtual void WaitForVBlank() const = 0;
		/**
		 * @brief Whether the output device supports hardware accelerated compositing of several layers of content (overlay, cursor, primary...),
		 * without doing the blending of the framebuffers in software.
		 * 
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
		 * This is usually a slow call for graphics APIs, this is the responsibility of the implementation to cache the results.
		 * Some display modes might have Height == 0 and Width == 0 (calling GetAspectRatio is invalid) or invalid refresh rate. This can happend :
		 * - When the driver just wants to signal support of the format but doesn't provide any appropriate resolutions
		 * 
	 	 * D3D : IDXGIOutput::GetDisplayModeList, IDXGIOutput1::GetDisplayModeList1
		 * 
		 * @return A vector of all supported display modes for the given format.
		 */
		[[nodiscard]] virtual std::vector<DisplayMode> GetAllSupportedDisplayModes(ResourceFormat Format) const = 0;
		[[nodiscard]] virtual Earendil::Result<DisplayMode, std::string> GetMatchingSupportedMode(const DisplayMode& Mode) const = 0;
		[[nodiscard]] Earendil::Result<DisplayMode, std::string> GetMatchingSupportedModeBestRefreshRate(std::uint32_t Width, std::uint32_t Height, ResourceFormat Format);
		[[nodiscard]] Earendil::Result<DisplayMode, std::string> GetMatchingSupportedModeBestRefreshRate(std::uint32_t Width, std::uint32_t Height, ResourceFormatLayout FormatLayout);
		[[nodiscard]] virtual Earendil::Result<DisplayMode, std::string> GetBestSupportedDisplayMode(ResourceFormat Format) const = 0;
		[[nodiscard]] std::vector<RefreshRate> GetAvailableRefreshRates(const DisplayMode& Mode) const;

		// Color and HDR management

		/**
		 * @brief Use the special value HDRStandard::ANY_HDR to query for best HDR support.
		 * @param HDRMode 
		 * @return 
		 */
		[[nodiscard]] virtual bool IsHDRDisplaySupported(HDRStandard HDRMode) const = 0;
		[[nodiscard]] virtual std::vector<HDRStandard> GetSupportedHDRStandards() const = 0;
		[[nodiscard]] virtual inline bool IsAnyHDRDisplaySupported() const
		{
			for (HDRStandard hdr_standard : GetSupportedHDRStandards())
			{
				// ASSERT(IsHDRDisplaySupported(hdr_standard));
				if (IsHDRStandardHDR(hdr_standard))
				{
					return true;
				}
			}
			return false;
		}
		/**
		 * @brief Sets the color and luminance metadata for the current display mode.
		 * For HDR displays, this will set HDR metadata.
		 * @param Properties 
		 */
		[[nodiscard]] virtual void SetDisplayColorimetry(const DisplayColorProperties& Properties) = 0;
		/**
		 * @brief Default implementation : SetDisplayColorimetry(const DisplayColorProperties& Properties)
		 * 
		 * with a DisplayColorProperties having its HDRMode field set to the provided HDRMode, and other fields set to std::nullopt.
		 * @param HDRMode 
		 */
		[[nodiscard]] virtual void SetDisplayColorimetry(HDRStandard HDRMode);
		/**
		 * @brief Returns the current color, luminance, display properties.
		 * Can be used to query whether HDR is currently active.
		 * @return The current color properties of the display or an error message.
		 */
		[[nodiscard]] virtual Earendil::Result<DisplayColorProperties, std::string> GetDisplayColorimetry() const = 0;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_IGRAPHICS_OUTPUT_DEVICE_H