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

namespace Earendil::Graphics
{
	class IGraphicsDevice;

	/**
	 * @brief This service is meant to be called by the IGraphicsService and not used directly.
	 */
	class IDisplayManagementService
	{
	public:
		using ContextCompatibilityType = const IGraphicsDevice&;

		virtual ~IDisplayManagementService() = default;

		[[nodiscard]] virtual bool IsContextCompatible(ContextCompatibilityType Context) const = 0;

		// Query compatibility methods

		[[nodiscard]] virtual bool IsHDRModeSupportedOnPlatform(HDRStandard Mode) const = 0;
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
		 * @brief Sets a new HDR/SDR mode. Some HDR modes can be unsupported, resulting in an error message being returned.
		 * This method should check if HDR is available on the current monitor or the platform using one of these :
		 * - IsHDRSupportedByPlatform
		 * - IsHDRAvailable
		 * - IsHDRCapable(MonitorHandle Monitor, HDRStandard Mode) (PREFERRED)
		 * 
		 * The method returns the set HDR mode, which will usually be the same as the requested input "Mode".
		 * It can differ if the implementation finds a more suitable mode to set based on hardware configuration.
		 * @param Monitor The target monitor.
		 * @param Mode The requested HDR/SDR mode. Use HDRStandard::SDR to disable HDR.
		 * @return 
		 */
		[[nodiscard]] virtual Earendil::Result<HDRStandard, std::string> SetHDRMode(MonitorHandle Monitor, HDRStandard Mode) = 0;
		/**
		 * @brief Sets the new HDR/SDR mode with metadata. Don't use this method for SDR, use the overload without the ColorProperties parameter.
		 * @param Monitor The target monitor.
		 * @param Mode The new HDRStandard.
		 * @param ColorProperties The display color properties to use as metadata.
		 * @return
		 */
		[[nodiscard]] virtual Earendil::Result<HDRStandard, std::string> SetHDRMode(MonitorHandle Monitor, HDRStandard Mode, const Earendil::Graphics::DisplayColorProperties &ColorProperties) = 0;
		/**
		 * @brief Sets (optional) HDR metadata for the current HDR mode (which can be queried with GetCurrentHDRMode).
		 * @param Monitor The target monitor.
		 * @param ColorProperties The display color properties to use as metadata.
		 */
		virtual void UpdateHDRMetaDataForCurrentMode(MonitorHandle Monitor, const Earendil::Graphics::DisplayColorProperties &ColorProperties) = 0;
		[[nodiscard]] virtual Earendil::Result<HDRStandard, std::string> GetCurrentHDRMode(MonitorHandle Monitor) const = 0;
		[[nodiscard]] virtual Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetCurrentHDRMetaData(MonitorHandle Monitor) const = 0;
		[[nodiscard]] virtual Earendil::Graphics::ResourceFormat GetBestResourceFormatForHDRMode(HDRStandard Mode) const = 0;
		// TODO : add a getter for best resource format for each mode

		[[nodiscard]] static inline constexpr const std::string_view GetServiceUniqueName()
		{
			return "DISPLAY_MANAGEMENT_SERVICE";
		}
	};
}

#endif // EARENDIL_CORE_GRAPHICS_DISPLAY_MANAGEMENT_SERVICE_H