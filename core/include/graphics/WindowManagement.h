#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_WINDOW_MANAGEMENT_H
#define EARENDIL_CORE_GRAPHICS_WINDOW_MANAGEMENT_H

namespace Earendil::Graphics
{
	/**
	 * \brief Opaque type for a platform-specific handle to a window.
	 * On windows this is a HWND.
	 */
	using WindowHandle = void *;
}

#endif // EARENDIL_CORE_GRAPHICS_WINDOW_MANAGEMENT_H