#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_DISPLAY_MANAGEMENT_SERVICE_H
#define EARENDIL_CORE_GRAPHICS_DISPLAY_MANAGEMENT_SERVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <service/Service.h>
#include <graphics/DisplayMode.h> // HDRStandard, MonitorHandle
#include <graphics/ColorSpace.h> // DisplayColorProperties
#include <graphics/ResourceFormat.h> // ResourceFormat
#include <common/Result.h> // Result

#include <string> // std::string
#include <optional> // std::optional

namespace Earendil::Graphics
{
	class IGraphicsDevice;
	class IGraphicsOutputDevice;

	struct IDisplayManagementServiceContext
	{
	public:
		/**
		 * @brief Mandatory, current active graphics device, such as NVIDIA/AMD/Intel GPU
		 */
		const IGraphicsDevice& GraphicsDevice;
		/**
		 * @brief Optional.
		 */
		// TODO : in C++26, use std::optional with const reference
		const IGraphicsOutputDevice *OutputDevice{ nullptr };
	};

	/**
	 * @brief This service is meant to be called by the IGraphicsService and not used directly.
	 */
	class IDisplayManagementService
	{
	public:
		using ContextCompatibilityType = Earendil::Graphics::IDisplayManagementServiceContext;

		virtual ~IDisplayManagementService() = default;

		/**
		 * @brief See IsContextCompatible_Internal for virtual implementation
		 * @param Context 
		 * @return 
		 */
		[[nodiscard]] EARENDIL_API bool IsContextCompatible(ContextCompatibilityType Context) const;

		[[nodiscard]] virtual bool CanAccessMonitor(Earendil::Graphics::MonitorHandle Monitor) const = 0;
		/**
		 * @brief Default implementation : calls CanAccessMonitor(Monitor.GetConnectedMonitor()) if Monitor.IsCurrentlyActive() is true, false otherwise.
		 * @param Monitor 
		 * @return 
		 */
		[[nodiscard]] EARENDIL_API virtual bool CanAccessMonitor(const Earendil::Graphics::IGraphicsOutputDevice& Monitor) const;

		// Query compatibility methods

		virtual bool IsHDRModeSupportedOnPlatform(HDRStandard Mode) const = 0;
		/**
		 * @brief Whether the current display is HDR-capable and the platform/OS supports HDR output.
		 * For example, on windows, HDR support can be toggled on or off in the OS settings.
		 * 
		 * Doesn't check for any particular HDRStandard.
		 * @param Monitor The target monitor.
		 * @return 
		 */
		[[nodiscard]] virtual bool IsHDRAvailable(MonitorHandle Monitor) const = 0;

		/**
		 * @brief This is the method you're the most likely to use.
		 * It should check all of the above (IsHDRAvailable and IsHDRModeSupportedOnPlatform) but also make sure that
		 * this precise monitor is HDR-capable and doesn't have HDR force disabled in the OSD menu.
		 * 
		 * This doesn't man that the monitor is currently set up in HDR mode.
		 * @param Monitor The target monitor.
		 * @param Mode The HDR mode to check. HDRStandard::SDR is expected to be supported at all times.
		 * @return 
		 */
		[[nodiscard]] virtual bool IsHDRCapable(MonitorHandle Monitor, HDRStandard Mode) const = 0;

		// HDR configuration getters/setters

		/**
		 * @brief Sets the new HDR/SDR mode with metadata. Some HDR modes can be unsupported, resulting in an error message being returned.
		 * 
		 * This method should check if HDR is available on the current monitor or the platform using one of these :
		 * - IsHDRSupportedByPlatform
		 * - IsHDRAvailable
		 * - IsHDRCapable(MonitorHandle Monitor, HDRStandard Mode) (PREFERRED)
		 * 
		 * The method returns the set HDR mode, which will usually be the same as the requested input "Mode".
		 * It can differ if the implementation finds a more suitable mode to set based on hardware configuration.
		 * @param Monitor The target monitor.
		 * @param Mode The new HDRStandard.
		 * @param ColorProperties The display color properties to use as metadata.
		 * @return
		 */
		[[nodiscard]] virtual Earendil::Result<HDRStandard, std::string> SetHDRMode(MonitorHandle Monitor, const Earendil::Graphics::DisplayColorProperties& ColorProperties) = 0;
		// TODO : this should call GetCurrentDisplayColorProperties(), check if valid, and return HDRMode
		[[nodiscard]] virtual Earendil::Result<HDRStandard, std::string> GetCurrentHDRMode(MonitorHandle Monitor) const = 0;
		[[nodiscard]] virtual Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetCurrentDisplayColorProperties(MonitorHandle Monitor) const = 0;
		/**
		 * @brief The return type is optional in case the service wants to let the IGraphicsService decide.
		 * @param Mode 
		 * @return 
		 */
		[[nodiscard]] virtual std::optional<Earendil::Graphics::ResourceFormat> GetBestResourceFormatForHDRMode(HDRStandard Mode) const = 0;

		[[nodiscard]] static inline constexpr const std::string_view GetServiceUniqueName()
		{
			return "DISPLAY_MANAGEMENT_SERVICE";
		}

	protected:
		[[nodiscard]] virtual bool IsContextCompatible_Internal(const ContextCompatibilityType& Context) const = 0;
	};

	static_assert(Earendil::Service::ServiceInterface<IDisplayManagementService>);
}

#endif // EARENDIL_CORE_GRAPHICS_DISPLAY_MANAGEMENT_SERVICE_H