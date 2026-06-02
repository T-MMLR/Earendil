#pragma once

#ifndef EARENDIL_APP_PLATFORM_INFO_H
#define EARENDIL_APP_PLATFORM_INFO_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <optional> // std::optional
#include <string> // std::string

namespace Earendil::App
{
	/**
	 * This enum identify a known platform.
	 * A program may run on any other platform not part of this list.
	 */
	enum class KnownPlatform
	{
		WINDOWS,
		LINUX,
		MAC,
		PS5,
		XBOX_SERIES,
		ANDROID
	};

	enum class PlatformArchitecture
	{
		x86,
		x64,
		ARM32,
		ARM64
	};

	[[nodiscard]] EARENDIL_API extern std::optional<KnownPlatform> PlatformGetKnownPlatform();
	[[nodiscard]] EARENDIL_API extern std::optional<PlatformArchitecture> PlatformGetKnownPlatformArchitecture();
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