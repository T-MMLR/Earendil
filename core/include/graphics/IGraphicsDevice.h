#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_H
#define EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <graphics/IGraphicsOutputDevice.h> // IGraphicsOutputDevice
#include <memory> // std::shared_ptr
#include <string> // std::string
#include <cstddef> // std::size_t
#include <cstdint> // std::uint64_t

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
	 * @brief Some known common device vendors (IHV : Independent Hardware Vendor). If the IGraphicsDevice instance doesn't have a known vendor,
	 * use GraphicsDeviceVendor::UNKNOWN. Platform agnostic, the integer values do  not correspond to actual VendorId
	 * values (such as in DXGI_ADAPTER_DESC). Each IGraphicsService implementation should translate their own VendorId values
	 * to this enum.
	 */
	enum class GraphicsDeviceVendor
	{
		UNKNOWN,
		AMD,
		NVIDIA,
		INTEL,
		MICROSOFT,
		ARM,
		BROADCOM,
		QUALCOMM,
		APPLE
	};

	/**
	 * D3D : DXGI_QUERY_VIDEO_MEMORY_INFO
	 * Vulkan : VkPhysicalDeviceMemoryProperties
	 */
	struct GraphicsDeviceMemory
	{
	public:
		/**
		 * Should match GraphicsDeviceFeatures::IsUMA.
		 */
		bool IsUMA{ false };
	};

	using DeviceLUID = std::uint64_t;

	constexpr inline DeviceLUID INVALID_LUID{ static_cast<DeviceLUID>(0) };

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
		[[nodiscard]] virtual Earendil::Graphics::GraphicsDeviceMemory GetCurrentMemoryInfo() const = 0;
		/**
		 * @brief Getter for the vendor ID, if it is among the known vendor enum.
		 * @return The vendor enum value, or GraphicsDeviceVendor::UNKNOWN.
		 */
		[[nodiscard]] virtual GraphicsDeviceVendor GetKnownVendor() const = 0;
		[[nodiscard]] virtual DeviceLUID GetLUID() const = 0;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_H


