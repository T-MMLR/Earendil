#pragma once

#ifndef EARENDIL_PLUGINS_NVIDIA_DISPLAY_MANAGEMENT_SERVICE_H
#define EARENDIL_PLUGINS_NVIDIA_DISPLAY_MANAGEMENT_SERVICE_H

#include <graphics/IDisplayManagementService.h>

#include <service/SelfRegisteringService.h> // SelfRegisteringService

#include <nvapi.h> // NvU32

namespace Earendil::Graphics
{
	class NVidiaDisplayManagementService final : public Service::SelfRegisteringService<IDisplayManagementService>
	{
	public:
		[[nodiscard]] bool CanAccessMonitor(Earendil::Graphics::MonitorHandle Monitor) const override;
		[[nodiscard]] Earendil::Result<Earendil::Graphics::EDIDRawData, std::string> GetEDID(Earendil::Graphics::MonitorHandle Monitor, std::optional<Earendil::Graphics::EDIDSource> QueriedSource) const override;


		[[nodiscard]] bool IsHDRStandardAllowedOnPlatform(HDRStandard Mode) const override;
		[[nodiscard]] Earendil::EmptyResult<std::string> SetSystemHDREnabled(MonitorHandle Monitor, HDRStandard Mode) const override;
		[[nodiscard]] Earendil::Result<HDRStandard, std::string> GetSystemHDREnabled(MonitorHandle Monitor) const override;
		[[nodiscard]] HDRStandardMonitorSupport GetHDRMonitorSupport(MonitorHandle Monitor, HDRStandard Mode) const override;
		[[nodiscard]] std::vector<HDRStandard> GetAllSupportedHDRStandardsOnMonitor(MonitorHandle Monitor) const override;


		[[nodiscard]] Earendil::Result<HDRStandard, std::string> SetHDRDisplayMode(MonitorHandle Monitor, HDRStandard HDRMode) override;
		[[nodiscard]] Earendil::Result<HDRStandard, std::string> GetCurrentHDRDisplayMode(MonitorHandle Monitor) const override;

		Earendil::Result<HDRStandard, std::string> SetDisplayColorimetry(MonitorHandle Monitor, const Earendil::Graphics::DisplayColorProperties& ColorProperties) override;
		[[nodiscard]] Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetCurrentColorimetry(MonitorHandle Monitor) const override;
		[[nodiscard]] std::optional<Earendil::Graphics::ResourceFormat> GetBestResourceFormatForHDRMode(HDRStandard Mode) const override;

	protected:
		/**
		 * @brief Check whether the IGraphicsDevice is a NVIDIA GPU.
		 * @param Context The IGraphicsDevice to check.
		 * @return
		 */
		[[nodiscard]] bool IsContextCompatible_Internal(const ContextCompatibilityType& Context) const override;

	private:
		// There are utility wrapper methods for NVAPI, which are meant to be called by the overridden public methods

		[[nodiscard]] Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetDisplayColorimetrySDR(::NvU32 DisplayID) const;
		// Sets SDR colorimetry and SDR mode
		[[nodiscard]] Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> SetDisplayColorimetrySDR(::NvU32 DisplayID, const Earendil::Graphics::DisplayColorProperties& NewColorProperties) const;
		[[nodiscard]] Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetDisplayColorimetryHDR(::NvU32 DisplayID) const;
		// Sets HDR colorimetry and HDR mode
		[[nodiscard]] Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> SetDisplayColorimetryHDR(::NvU32 DisplayID, const Earendil::Graphics::DisplayColorProperties& NewColorProperties) const;
		

		[[nodiscard]] Earendil::Result<Earendil::Graphics::HDRStandard, std::string> GetDisplayDynamicRange(::NvU32 DisplayID) const;
		[[nodiscard]] Earendil::Result<Earendil::Graphics::HDRStandard, std::string> SetDisplayDynamicRange(::NvU32 DisplayID, const Earendil::Graphics::HDRStandard& DynamicRangeMode) const;

	private:
		// Arbitrary initialization, update if needed
		HDRStandard CachedCurrentHDRMode{ HDRStandard::SDR };		
	};
}

#endif // EARENDIL_PLUGINS_NVIDIA_DISPLAY_MANAGEMENT_SERVICE_H