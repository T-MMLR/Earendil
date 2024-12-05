#pragma once

#ifndef EARENDIL_CORE_ASSERTS_H
#define EARENDIL_CORE_ASSERTS_H

#include <common/CommonDefines.h> // EARENDIL_PLATFORM_<...>, EARENDIL_DEBUG

#include <exception> // std::terminate

#define NO_OP ((void) 0)

/**
 * All build types
 */
#define ASSERT(x) NO_OP // TODO : call std::terminate

/**
 * All build types
 */
#define ASSERT_EQUAL(x, y) NO_OP

/**
 * Debug only. 
 */
#if defined(EARENDIL_DEBUG)
#define ASSERT_DEBUG(x) NO_OP
#else
#define ASSERT_DEBUG(x) NO_OP
#endif

/**
 * Debug only.
 */
#if defined(EARENDIL_DEBUG)
#define ASSERT_EQUAL_DEBUG(x, y) NO_OP
#else
#define ASSERT_EQUAL_DEBUG(x, y) NO_OP
#endif

/**
 * All build types.
 */
#define PANIC() NO_OP

/**
 * Debug only.
 * In C++26, use std::breakpoint.
 */
#if defined(EARENDIL_DEBUG)
	#if defined(__clang__)
		#if defined(__has_builtin) && __has_builtin(__builtin_debugtrap) \
				#define BREAK_DEBUG() __builtin_debugtrap() \
		#else
			#define BREAK_DEBUG() NO_OP
		#endif
	#elif defined(__GNUC__) || defined(__GNUG__)
		#define BREAK_DEBUG() NO_OP
	#elif defined(_MSC_VER)
		#define BREAK_DEBUG() __debugbreak()
	#else
		#define BREAK_DEBUG() NO_OP
	#endif
#else
	#define BREAK_DEBUG() NO_OP
#endif

#endif // EARENDIL_CORE_ASSERTS_H
