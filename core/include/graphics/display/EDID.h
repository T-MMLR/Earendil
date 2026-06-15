#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_DISPLAY_EDID_H
#define EARENDIL_CORE_GRAPHICS_DISPLAY_EDID_H

#include <cstdint> // std::uint32_t, std::byte
#include <vector> // std::vector

namespace Earendil::Graphics
{
	enum class EDIDSource
	{
		EDID_RAW_MONITOR,
		EDID_GRAPHICS_DRIVER,
		EDID_USER_SOFTWARE,
		EDID_OS
	};

	/**
	 *  See this doc for binary format : https://wiki.osdev.org/EDID
	 * 
	 * @brief 
	 */
	class EDIDRawData final
	{
	public:
		std::uint32_t EDIDVersion;
		std::vector<std::byte> RawData;
		EDIDSource Source;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_DISPLAY_EDID_H