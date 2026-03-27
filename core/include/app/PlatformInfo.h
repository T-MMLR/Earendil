#pragma once

#ifndef EARENDIL_APP_PLATFORM_INFO_H
#define EARENDIL_APP_PLATFORM_INFO_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <optional> // std::optional
#include <string> // std::string

namespace Earendil::App
{
	enum class KnownPlatform
	{
		WINDOWS,
		LINUX,
		MAC,
		PS5,
		XBOX_SERIES,
		ANDROID
	};

	[[nodiscard]] EARENDIL_API extern std::optional<KnownPlatform> PlatformGetKnownPlatform();
	[[nodiscard]] EARENDIL_API extern std::string PlatformGetOSDescription();

	[[nodiscard]] inline bool Is(KnownPlatform Platform) {
		static std::optional<KnownPlatform> current_platform{ PlatformGetKnownPlatform() };
		if (current_platform.has_value())
		{
			return current_platform.value() == Platform;
		}
		return false;
	}
}

#endif // EARENDIL_APP_PLATFORM_INFO_H