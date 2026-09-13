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
	class IGraphicsDriverService;

	/**
	 * @brief Represents the type of graphics device, either software or hardware.
	 * The value UNKNOWN is used when the type can not be determined.
	 */
	enum class GraphicsDeviceType
	{
		UNKNOWN,
		SOFTWARE,
		HARDWARE
	};

	/**
	 * @brief Some known common device vendors (also called IHV : Independent Hardware Vendor). If the IGraphicsDevice instance doesn't have a known vendor,
	 * use GraphicsDeviceVendor::UNKNOWN. Platform agnostic, the integer values do not correspond to actual VendorId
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

	struct ProcessGraphicsDeviceMemory
	{
	public:
		std::size_t ProcessMaxMemory{ 0 };
		std::size_t ProcessUsedMemory{ 0 };
		std::size_t ProcessMaxMemoryForReservation{ 0 };
		std::size_t ProcessUsedMemoryForReservation{ 0 };
	};

	/**
	 * D3D : DXGI_QUERY_VIDEO_MEMORY_INFO
	 * Vulkan : VkPhysicalDeviceMemoryProperties
	 */
	struct GraphicsDeviceMemory
	{
	public:
		// Common memory info for Graphics Device

		/**
		 * The amount of dedicated on device (VRAM) memory, in bytes. Doesn't take into account whether that memory is free or not.
		 * For discrete GPUs this is the VRAM size, this is the fastest memory.
		 * For UMA systems, this value can be 0 as there is no "dedicated" memory for graphics.
		 * 
		 * D3D : DXGI_ADAPTER_DESC::DedicatedVideoMemory
		 */
		std::size_t DedicatedDeviceMemory{ 0 };

		/**
		 * The amount of dedicated main system memory (CPU RAM) exclusively for graphics, like a VRAM extension, in bytes. Doesn't take into account whether that memory is free or not.
		 * This is a legacy, on most system it is always 0 (discrete GPU or UMA). This is slow memory.
		 * 
		 * D3D : DXGI_ADAPTER_DESC::DedicatedSystemMemory
		 */
		std::size_t ReservedSystemMemory{ 0 };

		/**
		 * The amount of dedicated main system memory (CPU RAM) shared dynamically between CPU and graphics, in bytes. Doesn't take into account whether that memory is free or not.
		 * Slower than dedicated device memory (VRAM).
		 * 
		 * D3D : DXGI_ADAPTER_DESC::SharedSystemMemory
		 */
		std::size_t SharedSystemMemory{ 0 };

		/**
		 * Should match GraphicsDeviceFeatures::IsUMA.
		 */
		bool IsUMA{ false };

		std::optional<ProcessGraphicsDeviceMemory> DeviceLocalMemorySegmentInfo;
		std::optional<ProcessGraphicsDeviceMemory> SystemSharedMemorySegmentInfo;
	};

	using DeviceLUID = std::uint64_t;

	constexpr inline DeviceLUID INVALID_LUID{ static_cast<DeviceLUID>(0) };

	/**
	 * @brief Represents a device : a physical hardware video card/GPU or a virtual device capable of rendering and outputting images.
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
		// TODO : add a GetGraphicsOutputDeviceByMonitorHandle
		[[nodiscard]] virtual GraphicsDeviceType GetDeviceType() const = 0;
		/**
		 * @brief This is the name of the graphics device.
		 * @return 
		 */
		[[nodiscard]] virtual std::string GetDeviceName() const = 0;
		[[nodiscard]] virtual const Earendil::Graphics::GraphicsDeviceFeatures& GetDeviceFeatures() const = 0;
		[[nodiscard]] virtual Earendil::Graphics::GraphicsDeviceMemory GetCurrentMemoryInfo() const = 0;
		/**
		 * @brief Getter for the vendor ID, if it is among the known vendor enum.
		 * @return The vendor enum value, or GraphicsDeviceVendor::UNKNOWN.
		 */
		[[nodiscard]] virtual GraphicsDeviceVendor GetKnownVendor() const = 0;
		[[nodiscard]] virtual DeviceLUID GetLUID() const = 0;

		[[nodiscard]] IGraphicsDriverService *GetGraphicsDriverService() const;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_H


