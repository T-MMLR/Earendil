#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_GRAPHICS_SERVICE_H
#define EARENDIL_CORE_GRAPHICS_GRAPHICS_SERVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <service/Service.h>
#include <graphics/GraphicsDeviceFeature.h> // GraphicsDeviceFeature
#include <graphics/IGraphicsDevice.h> // IGraphicsDevice, Earendil::Graphics::DeviceLUID, Earendil::Graphics::INVALID_LUID
#include <graphics/ResourceFormat.h> // ResourceFormatInfo, ResourceFormat, ResourceFormatValueFlags
#include <graphics/ISwapChain.h> // SwapChainCreationSettings, ISwapChain
#include <graphics/IPlatformWindow.h> // WindowHandle
#include <common/CommonMacros.h> // STRINGIFY

#include <iostream> // std::cout
#include <memory> // std::shared_ptr
#include <cstddef> // std::size_t
#include <array> // std::array
#include <optional> // std::optional
#include <unordered_map> // std::unordered_map
#include <concepts> // std::copyable, std::movable

namespace Earendil::Graphics
{
	// Forward declaration
	class IGraphicsLogicalDevice;

	struct GraphicsDeviceFilter
	{
	public:
		// 1st : LUID
		std::optional<DeviceLUID> LUID;
		// 2nd : Graphics device index (between 0 and GetGraphicsDevicesCount excluded)
		std::optional<std::size_t> DeviceIndex;
		// 3rd : Description/Name
		std::optional<std::string> Description;
		// 4th : Known VendorId
		std::optional<GraphicsDeviceVendor> Vendor;
		// 5th : HW/SW or keep to default (UNKNOWN) if you want to ignore
		GraphicsDeviceType DeviceType{ GraphicsDeviceType::UNKNOWN };

		// Always checked
		GraphicsDeviceFeatures RequiredFeatures;
	};
	static_assert(std::copyable<GraphicsDeviceFeatures>);
	static_assert(std::movable<GraphicsDeviceFeatures>);

	class IGraphicsService
	{
	public:
		EARENDIL_API IGraphicsService();
		virtual ~IGraphicsService() = default;

		[[nodiscard]] inline bool IsContextCompatible() const { return true; };

		/**
		 * @brief Each derived class should return the unique API name of the underlying implementation (e.g. D3D12, D3D11, Vulkan).
		 * 
		 * Can serve as a unique ID for the API type.
		 * 
		 * @return A string view of the API name of this implementation.
		 */
		[[nodiscard]] virtual const std::string_view GetAPIName() const = 0;

		/**
		 * @brief This is run once by the application loop to set some common settings variables.
		 * This should be a lightweight method, and avoid to create heavy state (this should be done in Initialize).
		 * After calling Setup, graphics devices should have been detected and available for selection.
		 * @param WantsDebugEnabled Whether to enable debug features.
		 */
		virtual void Setup(bool WantsDebugEnabled) = 0;
		/**
		 * @brief This is called by the application loop after the call to Setup, once per application.
		 */
		virtual void Initialize() = 0;
		virtual void Deinitialize() = 0;
		virtual void BeforeRenderFrame() = 0;
		
		[[nodiscard]] virtual std::shared_ptr<IGraphicsDevice> GetGraphicsDeviceByIndex(std::size_t Index) const = 0;
		[[nodiscard]] virtual std::shared_ptr<IGraphicsDevice> GetSoftwareGraphicsDevice() const = 0;
		[[nodiscard]] virtual std::size_t GetGraphicsDevicesCount() const = 0;
		/**
		 * @brief After the initialization process, the service has chosen a graphics device. Use
		 * this method to query it.
		 * @return The used graphics device. Can be nullptr if called too early (before initialization process).
		 */
		[[nodiscard]] virtual std::shared_ptr<IGraphicsDevice> GetUsedGraphicsDevice() const = 0;

		/**
		 * @brief Searches through the known graphics device for the first one that matches the search criteria.
		 * The priority of the filter arguments are detailed in the GraphicsDeviceFilter documentation.
		 * @param Filter The filter criteria.
		 * @return The first matching device or nullptr if no matching device or if no known devices.
		 */
		[[nodiscard]] virtual std::shared_ptr<IGraphicsDevice> FindBestMatchingDevice(const Earendil::Graphics::GraphicsDeviceFilter& Filter) const = 0;
		[[nodiscard]] virtual std::weak_ptr<IGraphicsLogicalDevice> GetGraphicsLogicalDevice() const = 0;

		// TODO : remove this, as a full graphics device refresh will invalidate the pointer
		/**
		 * @brief nullptr is allowed, in which case the implementation is free to select any IGraphicsDevice instance 
		 * exposed in GetGraphicsDeviceByIndex.
		 * @param GraphicsDevice 
		 */
		virtual void SetPreferredGraphicsDevice(std::shared_ptr<Earendil::Graphics::IGraphicsDevice> GraphicsDevice) = 0;
		virtual void SetPreferredGraphicsDevice(const Earendil::Graphics::GraphicsDeviceFilter& GraphicsDevice) = 0;
		virtual void ResetPreferredGraphicsDevice() = 0;
		[[nodiscard]] EARENDIL_API virtual std::size_t GetMaximumSupportedSwapchainBackBuffers() const;
		[[nodiscard]] virtual ResourceFormatValueFlags GetBestSupportedSwapchainFormatValue() const = 0;
		// TODO : provide some wrapper methods, per implementation, to create swapchains with the most common setups (such as the ALLOW_TEARING_IF_SUPPORTED flag)
		[[nodiscard]] virtual std::shared_ptr<ISwapChain> CreateSwapChain(const SwapChainCreationSettings& Settings) = 0;
		[[nodiscard]] virtual bool IsDebugEnabled() const = 0;
		[[nodiscard]] virtual bool SupportsRuntimeDeviceRemoval() const = 0;
		/**
		 * @brief Whether the graphics service supports displays with VRR (VSync off) and tearing.
		 * @return Tearing/VRR support.
		 */
		[[nodiscard]] virtual bool SupportsVariableRefreshRateTearingDisplay() const = 0;
		/**
		 * @brief Getter for the detailed resource format information. Not overrideable.
		 * The "constant" part of the format info (string name and number of components) is initialized in IGraphisService constructor and mustn't change (that's why they are private).
		 * The "runtime" part can be initialized by each implementation (derived class) and can also be unset to indicate lack of support.
		 * 
		 * @param FormatLayout The resource format identifier enum. Can be converted to an array index.
		 * @return The ResourceFormatInfo const ref associated with the provided format.
		 */
		[[nodiscard]] EARENDIL_API const Earendil::Graphics::ResourceFormatInfo& GetFormatInfo(Earendil::Graphics::ResourceFormatLayout Format) const;
		[[nodiscard]] EARENDIL_API Earendil::Graphics::ResourceFormat GetResourceFormatFromAPIEnumValue(std::uint32_t APIEnumValue) const;

		[[nodiscard]] static inline constexpr const std::string_view GetServiceUniqueName()
		{
			return "GRAPHICS_SERVICE";
		}

	protected:
		EARENDIL_API void SetFormatSupport(Earendil::Graphics::ResourceFormatLayout FormatLayout, const Earendil::Graphics::ResourceFormatInfo::SupportInfo& SupportInfo);
		EARENDIL_API void ResetAllFormatSupports();
	private:
		/**
		 * @brief Stores all the information for each format (identified by the enum ResourceFormat).
		 * Enum values are guaranteed to be contiguous and to start at 0, making them valid indices.
		 */
		std::array<ResourceFormatInfo, static_cast<std::size_t>(ResourceFormatLayout::NUM)> ResourceFormats;
		std::unordered_map<std::uint32_t, ResourceFormat> APIEnumValueToResourceFormat;
	};

	static_assert(Earendil::Service::ServiceInterface<IGraphicsService>);
}

#endif // EARENDIL_CORE_GRAPHICS_GRAPHICS_SERVICE_H
