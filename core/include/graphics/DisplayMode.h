#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_DISPLAY_MODE_H
#define EARENDIL_CORE_GRAPHICS_DISPLAY_MODE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Asserts.h> // ASSERT
#include <cstdint> // uint32_t, uint8_t

namespace Earendil::Graphics
{
	enum class ScanlineMode
	{
		UNKNOWN,
		PROGRESSIVE,
		/**
		 * @brief Odd-numbered lines.
		 */
		INTERLACED_UPPER_FIRST,
		/**
		 * @brief Even-numbered lines.
		 */
		INTERLACED_LOWER_FIRST,
	};

	/**
	 * @brief POD representing an IGraphicsOutputDevice supported display mode.
	 * Corresponding DXGI struct : DXGI_MODE_DESC.
	 */
	struct EARENDIL_API DisplayMode final
	{
	public:
		/**
		 * @brief Resolution width, in pixels.
		 */
		uint32_t Width;
		/**
		 * @brief Resolution height, in pixels.
		 */
		uint32_t Height;

		// TODO : add texture format here

		ScanlineMode ScanlineMode;


		constexpr float GetAspectRatio() const
		{
			ASSERT(Height > 0);
			ASSERT(Width >= 0);
			// Safe case
			if (Height == 0)
			{
				return 0.0f;
			}
			return static_cast<float>(Width) / static_cast<float>(Height);
		}
	};
}

#endif // EARENDIL_CORE_GRAPHICS_DISPLAY_MODE_H


