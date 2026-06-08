#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_DRIVER_GRAPHICS_DRIVER_SERVICE_H
#define EARENDIL_CORE_GRAPHICS_DRIVER_GRAPHICS_DRIVER_SERVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <service/Service.h>

#include <string> // std::string

namespace Earendil::Graphics
{
	/**
	 * @brief Service for exposing graphics device driver features and details.
	 */
	class IGraphicsDriverService
	{
	public:
		virtual ~IGraphicsDriverService() = default;

		[[nodiscard]] inline bool IsContextCompatible() const { return true; };

		// Implement feature such as : agsCheckDriverVersion which should return if graphics driver is compatible, compatible but outdated or incompatible with current GAL
		// Implement feature such as : agsGetVersionNumber (as string, for display) or NvAPI_SYS_GetDriverAndBranchVersion
		[[nodiscard]] virtual std::string GetDriverVersionDescription() const = 0;
		// Implement a clear shader cache like Unreal Engine -clearPSODriverCache
		[[nodiscard]] virtual void ClearShaderCache() const = 0;
		// TODO : add a utility wrapper class that returns the correct values for the specified IGraphicsDevice


		[[nodiscard]] static inline constexpr const std::string_view GetServiceUniqueName()
		{
			return "GRAPHICS_DRIVER_SERVICE";
		}
	};
}


#endif // EARENDIL_CORE_GRAPHICS_DRIVER_GRAPHICS_DRIVER_SERVICE_H