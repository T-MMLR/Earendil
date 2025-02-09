#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_IGRAPHICS_OUTPUT_DEVICE_H
#define EARENDIL_CORE_GRAPHICS_IGRAPHICS_OUTPUT_DEVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <string> // std::string


namespace Earendil::Graphics
{
	using MonitorHandle = void *;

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

	class EARENDIL_API IGraphicsOutputDevice
	{
	public:
		virtual ~IGraphicsOutputDevice() = default;
		[[nodiscard]] virtual std::string GetName() const = 0;
		[[nodiscard]] virtual MonitorHandle GetConnectedMonitor() const = 0;
		[[nodiscard]] virtual MonitorRotation GetMonitorRotation() const = 0;
		virtual void WaitForVBlank() const = 0;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_IGRAPHICS_OUTPUT_DEVICE_H