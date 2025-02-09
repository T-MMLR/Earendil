#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_H
#define EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <graphics/IGraphicsOutputDevice.h> // IGraphicsOutputDevice
#include <memory> // std::shared_ptr
#include <string> // std::string
#include <cstddef> // std::size_t

namespace Earendil::Graphics
{
	class GraphicsDeviceFeatures;

	/**
	 * @brief Represents the type of graphics device, either software or hardware.
	 */
	enum class GraphicsDeviceType
	{
		UNKNOWN,
		SOFTWARE,
		HARDWARE
	};

	/**
	 * @brief Represents a device : a physical hardware video card/GPU or a virtual device capable of rendering and outputing images.
	 * DXGI : IDXGIAdapterX
	 * Vulkan : vk::PhysicalDevice
	 */
	class EARENDIL_API IGraphicsDevice
	{
	public:
		IGraphicsDevice() = default;
		virtual ~IGraphicsDevice() = default;
		[[nodiscard]] virtual std::shared_ptr<IGraphicsOutputDevice> GetGraphicsOutputDeviceByIndex(std::size_t Index) const = 0;
		[[nodiscard]] virtual std::size_t GetGraphicsOutputDevicesCount() const = 0;
		[[nodiscard]] virtual GraphicsDeviceType GetDeviceType() const = 0;
		[[nodiscard]] virtual std::string GetDeviceDescription() const = 0;
		[[nodiscard]] virtual const Earendil::Graphics::GraphicsDeviceFeatures& GetDeviceFeatures() const = 0;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_H


