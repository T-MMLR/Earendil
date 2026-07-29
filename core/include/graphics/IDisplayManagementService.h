#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_DISPLAY_MANAGEMENT_SERVICE_H
#define EARENDIL_CORE_GRAPHICS_DISPLAY_MANAGEMENT_SERVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <service/Service.h>
#include <graphics/DisplayMode.h> // HDRStandard, HDRStandardMonitorSupport, MonitorHandle
#include <graphics/ColorSpace.h> // DisplayColorProperties
#include <graphics/ResourceFormat.h> // ResourceFormat
#include <graphics/display/EDID.h> // EDID
#include <common/Result.h> // Result, EmptyResult

#include <string> // std::string
#include <optional> // std::optional
#include <vector> // std::vector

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
	 * 
	 * It handles managing advanced display configuration and information queries :
	 * - Getting HDR support and capabilities
	 * - Turning HDR on/off
	 * - Getting/setting display colorimetry and automatic tonemapping
	 */
	class IDisplayManagementService
	{
	public:
		using ContextCompatibilityType = Earendil::Graphics::IDisplayManagementServiceContext;

		virtual ~IDisplayManagementService() = default;

		/**
		 * @brief See IsContextCompatible_Internal for virtual implementation overridden by each derived class.
		 * @param Context 
		 * @return 
		 */
		[[nodiscard]] EARENDIL_API bool IsContextCompatible(ContextCompatibilityType Context) const;

		/**
		 * @brief If the monitor is not plugged on a certain GPU, it can't be controlled.
		 * Use this method to know if any of the other methods can work on this monitor.
		 * @param Monitor The monitor to query.
		 * @return true if the monitor can be accessed (query information and control display) by this service implementation, false otherwise.
		 */
		[[nodiscard]] virtual bool CanAccessMonitor(Earendil::Graphics::MonitorHandle Monitor) const = 0;
		/**
		 * @brief Default implementation : calls CanAccessMonitor(Monitor.GetConnectedMonitor()) if Monitor.IsCurrentlyActive() is true, false otherwise.
		 * @param Monitor 
		 * @return 
		 */
		[[nodiscard]] EARENDIL_API virtual bool CanAccessMonitor(const Earendil::Graphics::IGraphicsOutputDevice& Monitor) const;

		[[nodiscard]] virtual Earendil::Result<Earendil::Graphics::EDIDRawData, std::string> GetEDID(Earendil::Graphics::MonitorHandle Monitor, std::optional<Earendil::Graphics::EDIDSource> QueriedSource) const = 0;

		// Query HDR compatibility methods

		/**
		 * @brief Checks whether the platform and OS can allow this HDRStandard at all. This is a very coarse check.
		 * It doesn't take into account the actual monitor capabilities and configuration, nor the current enabled status.
		 * 
		 * On Windows : SDR, HDR10, HDR10_RAW_PASSTHROUGH, ANY_HDR, DOLBY_VISION and HDR10_PLUS_GAMING are supported by the OS.
		 * @param Mode 
		 * @return 
		 */
		[[nodiscard]] virtual bool IsHDRStandardAllowedOnPlatform(HDRStandard Mode) const = 0;

		/**
		 * @brief Sets the system-wide setting to allow HDR. This doesn't necessarily put the display in HDR mode, just allows it on the OS.
		 * Passing in nullptr for the Monitor param may be supported on a per-implementation basis. In that case it sets HDR allowed for all displays globally.
		 * @param Monitor The target monitor or nullptr for all.
		 * @param Mode The requested mode to enable.
		 * @return An error if the operation failed or if it can not be changed on this system.
		 */
		[[nodiscard]] virtual Earendil::EmptyResult<std::string> SetSystemHDREnabled(MonitorHandle Monitor, HDRStandard Mode) const = 0;
		/**
		 * @brief Gets the system-wide setting for HDR. It doesn't necessarily correspond to the current monitor HDR mode, just to the OS HDR enabled state.
		 * Passing in nullptr for the Monitor param may be supported on a per-implementation basis. In that case it gets HDR enables OS status for all displays globally.
		 * @param Monitor The target monitor or nullptr for all.
		 * @return The OS HDR enabled standard.
		 */
		[[nodiscard]] virtual Earendil::Result<HDRStandard, std::string> GetSystemHDREnabled(MonitorHandle Monitor) const = 0;

		/**
		 * @brief This is the method you're the most likely to use.
		 * It should check IsHDRStandardAllowedOnPlatform but also make sure that
		 * this precise monitor is HDR-capable and doesn't have HDR force disabled in the OSD menu.
		 * 
		 * This doesn't man that the monitor is currently set up in HDR mode nor that HDR is enabled in the OS settings (which can be checked with GetSystemHDREnabled).
		 * @param Monitor The target monitor.
		 * @param Mode The HDR mode to check. HDRStandard::SDR is expected to be supported at all times.
		 * @return 
		 */
		[[nodiscard]] virtual Earendil::Graphics::HDRStandardMonitorSupport GetHDRMonitorSupport(MonitorHandle Monitor, HDRStandard Mode) const = 0;
		[[nodiscard]] virtual std::vector<HDRStandard> GetAllSupportedHDRStandardsOnMonitor(MonitorHandle Monitor) const = 0;

		// HDR configuration getters/setters

		[[nodiscard]] virtual Earendil::Result<HDRStandard, std::string> SetHDRDisplayMode(MonitorHandle Monitor, HDRStandard HDRMode) = 0;
		// TODO : this should call GetCurrentColorimetry(), check if valid, and return HDRMode
		[[nodiscard]] virtual Earendil::Result<HDRStandard, std::string> GetCurrentHDRDisplayMode(MonitorHandle Monitor) const = 0;
		/**
		 * @brief Sets the new HDR/SDR mode with metadata. Some HDR modes can be unsupported, resulting in an error message being returned.
		 *
		 * This method should check if HDR is available on the current monitor or the platform using one of these :
		 * - IsHDRSupportedByPlatform
		 * - GetHDRMonitorSupport(MonitorHandle Monitor, HDRStandard Mode) (PREFERRED)
		 *
		 * The method returns the set HDR mode, which will usually be the same as the requested input "Mode".
		 * It can differ if the implementation finds a more suitable mode to set based on hardware configuration.
		 * @param Monitor The target monitor.
		 * @param Mode The new HDRStandard.
		 * @param ColorProperties The display color properties to use as metadata.
		 * @return
		 */
		[[nodiscard]] virtual Earendil::Result<HDRStandard, std::string> SetDisplayColorimetry(MonitorHandle Monitor, const Earendil::Graphics::DisplayColorProperties &ColorProperties) = 0;
		[[nodiscard]] virtual Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetCurrentColorimetry(MonitorHandle Monitor) const = 0;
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