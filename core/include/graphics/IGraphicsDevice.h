#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_H
#define EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <graphics/IGraphicsOutputDevice.h> // IGraphicsOutputDevice, MonitorHandle
#include <memory> // std::shared_ptr, std::weak_ptr
#include <string> // std::string
#include <cstddef> // std::size_t
#include <cstdint> // std::uint64_t
#include <vector> // std::vector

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
		/**
		 * @brief Ex : WARP
		 */
		SOFTWARE,
		HARDWARE_ANY,
		HARDWARE_DEDICATED,
		/**
		 * @brief Integrated GPU (iGPU) or APU (unified architecture).
		 */
		HARDWARE_INTEGRATED,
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

	/**
	 * @brief
	 * 
	 * D3D : DXGI_QUERY_VIDEO_MEMORY_INFO
	 */
	struct ProcessGraphicsMemoryUsage
	{
	public:
		/**
		 * D3D : DXGI_QUERY_VIDEO_MEMORY_INFO::Budget
		 */
		std::size_t ProcessMaxMemory{ 0 };
		std::size_t ProcessUsedMemory{ 0 };
		std::size_t ProcessMaxMemoryForReservation{ 0 };
		std::size_t ProcessUsedMemoryForReservation{ 0 };
	};

	/**
	 * D3D : DXGI_QUERY_VIDEO_MEMORY_INFO
	 * Vulkan : VkPhysicalDeviceMemoryProperties
	 * 
	 * See : https://learn.microsoft.com/en-us/windows-hardware/drivers/display/calculating-graphics-memory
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
		 * The amount of dedicated main system memory (CPU RAM) allocated at boot time exclusively for graphics, like a VRAM extension, in bytes. Doesn't take into account whether that memory is free or not.
		 * This is a legacy/obsolete, on most system it is always 0 (discrete GPU or UMA). This is slow memory.
		 * It can not be used by the CPU for any other task than graphics.
		 * 
		 * D3D : DXGI_ADAPTER_DESC::DedicatedSystemMemory
		 */
		std::size_t ReservedSystemMemory{ 0 };

		/**
		 * The amount of main system memory (CPU RAM) shared dynamically between CPU and graphics, in bytes. Doesn't take into account whether that memory is free or not.
		 * Slower than dedicated device memory (VRAM).
		 * 
		 * D3D : DXGI_ADAPTER_DESC::SharedSystemMemory
		 */
		std::size_t SharedSystemMemory{ 0 };

		/**
		 * Should match GraphicsDeviceFeatures::IsUMA.
		 */
		bool IsUMA{ false };

		std::optional<ProcessGraphicsMemoryUsage> DeviceLocalMemorySegment;
		std::optional<ProcessGraphicsMemoryUsage> SystemSharedMemorySegment;
	};

	using DeviceLUID = std::uint64_t;

	constexpr inline DeviceLUID INVALID_LUID{ static_cast<DeviceLUID>(0) };

	/*
	 * NVIDIA architecture (GB202, Blackwell 2.0) :
	 * - 12 GPC (Graphics Processing Clusters)
	 *   Each GPU has a dedicated Raster Engine and two ROP partition (each with 8 ROP units and 8 Texture Processing Cluster)
	 * - 96 TPC total (Texture Processing Clusters)
	 *   Each TPC contains 8 PolyMorph Engines (tessellation) and 2 SM
	 * - 192 SM (Streaming Multiprocessor). Each SM contains cores (CUDA, Tensor, RT), warp scheduling
	 * - 2 FP64 cores (ALU ?) per SM
	 *   FP64 core is 1/64th TFLOP rate of FP32
	 * - FP64 tensor cores (The small number of 64 FP cores/tensor cores is for 64 bits operation correctness compatibility)
	 * - 128 CUDA cores per SM
	 * - 1 RT core gen 4 (Blackwell), 4 tensor core gen 5 (Blackwell) per SM
	 * - 4 TU (Texture Unit) per SM
	 * - 256 KB register file per SM (16384 32-bits registers)
	 * - 128 KB of memory, used for L1 and shared memory (configured for each usage based on the workload)
	 * - 24576 CUDA cores total (TODO : what is is ?)
	 * - 512 bit memory bus
	 * - 16 32-bits memory controller (TODO : what does 32 bits mean in this context, what do the memory controller do)
	 * - 128 MB pool of L2 cache (96MB for RTX 5090)
	 * 
	 */

	struct GraphicsDeviceInfo
	{
	public:
		GraphicsDeviceType DeviceType;
		std::string Name;
		GraphicsDeviceMemory DeviceMemory;
		GraphicsDeviceVendor Vendor;
		DeviceLUID LUID;
	};

	/**
	 * @brief Represents a device : a physical hardware video card/GPU or a virtual device capable of rendering and outputting images.
	 * DXGI : IDXGIAdapterX
	 * Vulkan : vk::PhysicalDevice
	 */
	class EARENDIL_API IGraphicsDevice
	{
	public:
		virtual ~IGraphicsDevice() = default;
		[[nodiscard]] virtual std::shared_ptr<IGraphicsOutputDevice> GetGraphicsOutputDeviceByIndex(std::size_t Index) const = 0;
		[[nodiscard]] virtual std::size_t GetGraphicsOutputDevicesCount() const = 0;

		// TODO : replace individual getters by this and fill once at initialization
		// [[nodiscard]] const GraphicsDeviceInfo& GetDeviceInfo() const;

		// Or : have each of these getter methods be non-virtual, first call a service implementation for the value otherwise fallback to protected virtual method
		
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

		[[nodiscard]] IGraphicsDriverService* GetGraphicsDriverService() const;
		[[nodiscard]] std::vector<std::weak_ptr<IGraphicsOutputDevice>> GetGraphicsOutputDevicesConnectedToMonitor(Earendil::Graphics::MonitorHandle Monitor);

	protected:
		GraphicsDeviceInfo Info;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_H


