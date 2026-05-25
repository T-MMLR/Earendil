#pragma once

#ifndef EARENDIL_PLUGINS_NVIDIA_DISPLAY_MANAGEMENT_SERVICE_H
#define EARENDIL_PLUGINS_NVIDIA_DISPLAY_MANAGEMENT_SERVICE_H

#include <graphics/IDisplayManagementService.h>

#include <service/SelfRegisteringService.h> // SelfRegisteringService

namespace Earendil::Graphics
{
	class NVidiaDisplayManagementService final : public Service::SelfRegisteringService<IDisplayManagementService>
	{
	public:
		/**
		 * @brief Check whether the IGraphicsDevice is a NVIDIA GPU.
		 * @param Context The IGraphicsDevice to check.
		 * @return 
		 */
		[[nodiscard]] bool IsContextCompatible(ContextCompatibilityType Context) const override;
		[[nodiscard]] bool IsHDRModeSupportedOnPlatform(HDRStandard Mode) const override;
		[[nodiscard]] bool IsHDRAvailable(MonitorHandle Monitor) const override;
		[[nodiscard]] bool IsHDRCapable(MonitorHandle Monitor, HDRStandard Mode) const override;


		[[nodiscard]] Earendil::Result<HDRStandard, std::string> SetHDRMode(MonitorHandle Monitor, HDRStandard Mode) override;
		[[nodiscard]] Earendil::Result<HDRStandard, std::string> SetHDRMode(MonitorHandle Monitor, HDRStandard Mode, const Earendil::Graphics::DisplayColorProperties& ColorProperties) override;
		void UpdateHDRMetaDataForCurrentMode(MonitorHandle Monitor, const Earendil::Graphics::DisplayColorProperties& ColorProperties) override;

		[[nodiscard]] Earendil::Result<HDRStandard, std::string> GetCurrentHDRMode(MonitorHandle Monitor) const override;
		[[nodiscard]] Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetCurrentHDRMetaData(MonitorHandle Monitor) const override;
		[[nodiscard]] Earendil::Graphics::ResourceFormat GetBestResourceFormatForHDRMode(HDRStandard Mode) const override;

	private:
		// Arbitrary initialization, update if needed
		HDRStandard CachedCurrentHDRMode{ HDRStandard::SDR };
	};
}

#endif // EARENDIL_PLUGINS_NVIDIA_DISPLAY_MANAGEMENT_SERVICE_H