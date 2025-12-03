#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_IGRAPHICS_OUTPUT_DEVICE_H
#define EARENDIL_CORE_GRAPHICS_IGRAPHICS_OUTPUT_DEVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <graphics/DisplayMode.h> // MonitorRotation, MonitorHandle
#include <string> // std::string
#include <optional> // std::optional



namespace Earendil::Graphics
{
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
		 * @brief Whether the output device supports hardware compositing of several layers of content (overlay, cursor, primary...),
		 * without doing the blending of the framebuffers in software.
		 * Often called "Multiplane Overlay"
		 * See : https://learn.microsoft.com/en-us/windows-hardware/drivers/display/multiplane-overlay-support
		 * See : https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_3/nf-dxgi1_3-idxgioutput2-supportsoverlays
		 * See : https://www.kernel.org/doc/html/next/gpu/amdgpu/display/mpo-overview.html
		 * @return true if multiplane composition/overlays is supported, false otherwise.
		 */
		[[nodiscard]] virtual bool SupportsHardwareMultiplaneOverlayComposition() const = 0;
		/**
		 * @brief If this is true, the output device is connected to the desktop.
		 * If false, it maybe in standby mode, or set inactive by the OS.
		 * @return true if the output device is currently connected and active.
		 */
		[[nodiscard]] virtual bool IsCurrentlyActive() const = 0;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_IGRAPHICS_OUTPUT_DEVICE_H