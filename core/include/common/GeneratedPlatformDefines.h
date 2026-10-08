#pragma once

#ifndef EARENDIL_CORE_COMMON_GENERATED_PLATFORM_DEFINES_H
#define EARENDIL_CORE_COMMON_GENERATED_PLATFORM_DEFINES_H

// Generated from CMake variables, do not modify directly

/**
 * Project compatibility version
 */
#define EARENDIL_VERSION_NUMBER 1
#define EARENDIL_PLATFORM_WINDOWS 1
/* #undef EARENDIL_PLATFORM_LINUX */
/* #undef EARENDIL_PLATFORM_MAC_OS */
/* #undef EARENDIL_PLATFORM_ANDROID */

// Test with #if defined(EARENDIL_DEBUG), if debug is not enabled it will not be defined
/* #undef EARENDIL_DEBUG */

// MSVC specific debug : sometimes in visual studio, when switching configuration, it doesn't correctly re-generate the CMakeLists.txt that generates this file
#if !defined(EARENDIL_DEBUG) && defined(_DEBUG)
	#define EARENDIL_DEBUG 1
#endif

#endif // EARENDIL_CORE_COMMON_GENERATED_PLATFORM_DEFINES_H
