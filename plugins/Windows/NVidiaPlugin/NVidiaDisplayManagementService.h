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
		[[nodiscard]] bool IsHDRStandardAllowedOnPlatform(HDRStandard Mode) const override;
		[[nodiscard]] HDRStandardMonitorSupport GetHDRStandardMonitorSupport(MonitorHandle Monitor, HDRStandard Mode) const override;
		[[nodiscard]] std::vector<HDRStandard> GetSupportedHDRStandardsOnMonitor(MonitorHandle Monitor) const override;


		[[nodiscard]] Earendil::Result<HDRStandard, std::string> SetHDRMode(MonitorHandle Monitor, const Earendil::Graphics::DisplayColorProperties& ColorProperties) override;

		[[nodiscard]] Earendil::Result<HDRStandard, std::string> GetCurrentHDRMode(MonitorHandle Monitor) const override;
		[[nodiscard]] Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetCurrentDisplayColorProperties(MonitorHandle Monitor) const override;
		[[nodiscard]] std::optional<Earendil::Graphics::ResourceFormat> GetBestResourceFormatForHDRMode(HDRStandard Mode) const override;

	protected:
		/**
		 * @brief Check whether the IGraphicsDevice is a NVIDIA GPU.
		 * @param Context The IGraphicsDevice to check.
		 * @return
		 */
		[[nodiscard]] bool IsContextCompatible_Internal(const ContextCompatibilityType& Context) const override;

	private:
		[[nodiscard]] Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetCurrentDisplayColorPropertiesSDR(::NvU32 DisplayID) const;

	private:
		// Arbitrary initialization, update if needed
		HDRStandard CachedCurrentHDRMode{ HDRStandard::SDR };
	};
}

#endif // EARENDIL_PLUGINS_NVIDIA_DISPLAY_MANAGEMENT_SERVICE_H