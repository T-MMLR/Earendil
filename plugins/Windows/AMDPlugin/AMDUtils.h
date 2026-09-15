#pragma once

#ifndef EARENDIL_PLUGINS_AMD_AMD_UTILS_H
#define EARENDIL_PLUGINS_AMD_AMD_UTILS_H

#include <graphics/driver/IGraphicsDriverService.h> // GraphicsDriverCompatibility

#include <common/IncludeBeforeWindowsHeaders.h>

#include <windows.h> // For amd_ags.h

#include <amd_ags.h> // AGSGPUInfo

namespace Earendil::AMD
{
	constexpr const char *const AMD_LOGGER{ "LogAMD" };

	constexpr Earendil::Graphics::GraphicsDriverCompatibility AGSToGraphicsDriverCompatibility(::AGSDriverVersionResult DriverVersion)
	{
		using Earendil::Graphics::GraphicsDriverCompatibility;
		switch (DriverVersion)
		{
		case ::AGSDriverVersionResult::AGS_SOFTWAREVERSIONCHECK_OK:
			return GraphicsDriverCompatibility::COMPATIBLE_UP_TO_DATE;
		case ::AGSDriverVersionResult::AGS_SOFTWAREVERSIONCHECK_OLDER:
			return GraphicsDriverCompatibility::COMPATIBLE_OUTDATED;
		case ::AGSDriverVersionResult::AGS_SOFTWAREVERSIONCHECK_UNDEFINED:
		default:
			return GraphicsDriverCompatibility::INCOMPATIBLE;
		}
		return GraphicsDriverCompatibility::INCOMPATIBLE;
	}
}

#endif // EARENDIL_PLUGINS_AMD_AMD_UTILS_H