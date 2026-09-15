#pragma once

#ifndef EARENDIL_PLUGINS_AMD_AMD_GRAPHICS_DRIVER_SERVICE_H
#define EARENDIL_PLUGINS_AMD_AMD_GRAPHICS_DRIVER_SERVICE_H

#include <graphics/driver/IGraphicsDriverService.h>
#include <service/SelfRegisteringService.h> // SelfRegisteringService

#include <common/IncludeBeforeWindowsHeaders.h>

#include <windows.h> // For amd_ags.h

#include <amd_ags.h> // AGSGPUInfo

namespace Earendil::Graphics
{
	class AMDGraphicsDriverService final : public Earendil::Service::SelfRegisteringService<IGraphicsDriverService>
	{
	public:
		explicit AMDGraphicsDriverService(::AGSGPUInfo *Info);

		Earendil::Result<Earendil::Graphics::GraphicsDriverVersion, std::string> GetDriverVersion() const override;
		Earendil::Result<Earendil::Graphics::GraphicsDriverCompatibility, std::string> GetCurrentDriverVersionCompatibility() const override;
		std::string GetDriverVersionDescription() const override;
		void ClearShaderCache() const override;
		bool IsContextCompatible_Internal(const ContextCompatibilityType &Context) const override;

	private:
		::AGSGPUInfo *GPUInfo{ nullptr };
	};
}

#endif // EARENDIL_PLUGINS_AMD_AMD_GRAPHICS_DRIVER_SERVICE_H