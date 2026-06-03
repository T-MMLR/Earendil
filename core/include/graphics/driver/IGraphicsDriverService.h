#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_DRIVER_GRAPHICS_DRIVER_SERVICE_H
#define EARENDIL_CORE_GRAPHICS_DRIVER_GRAPHICS_DRIVER_SERVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <service/Service.h>

namespace Earendil::Graphics
{
	class IGraphicsDriverService
	{
	public:
		virtual ~IGraphicsDriverService() = default;

		[[nodiscard]] inline bool IsContextCompatible() const { return true; };

		// Implement feature such as : agsCheckDriverVersion
		// Implement feature such as : agsGetVersionNumber (as string, for display)
		// Implement a clear shader cache like Unreal Engine -clearPSODriverCache
		// TODO : add a utility wrapper class that returns the correct values for the specified IGraphicsDevice


		[[nodiscard]] static inline constexpr const std::string_view GetServiceUniqueName()
		{
			return "GRAPHICS_DRIVER_SERVICE";
		}
	};
}


#endif // EARENDIL_CORE_GRAPHICS_DRIVER_GRAPHICS_DRIVER_SERVICE_H