#pragma once

#ifndef EARENDIL_CORE_COMMON_VERSION_H
#define EARENDIL_CORE_COMMON_VERSION_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <vector> // std::vector
#include <cstdint> // uint32_t
#include <string> // std::string
#include <optional> // std::optional

namespace Earendil
{
	class Version final
	{
	public:
		Version() = delete;

		EARENDIL_API [[nodiscard]] const std::string& ToString() const
	private:
		std::vector<std::uint32_t> Numbers;
		mutable std::optional<std::string> CachedFormattedVersion;
	};
}

#endif // EARENDIL_CORE_COMMON_VERSION_H