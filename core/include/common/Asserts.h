#pragma once

#ifndef EARENDIL_CORE_COMMON_ASSERTS_H
#define EARENDIL_CORE_COMMON_ASSERTS_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_PLATFORM_<...>, EARENDIL_DEBUG
#include <common/Logger.h>

#include <exception> // std::terminate

#if defined(_MSC_VER)
#define NO_OP __noop
#else
#define NO_OP (static_cast<void>(0))
#endif

/**
 * @brief When possible, use C++17's [[maybe_unused]] attribute.
 */
#if defined(_MSC_VER)
#define EARENDIL_REMOVE_UNUSED(X) (__noop(X))
#else
#define EARENDIL_REMOVE_UNUSED(X) (static_cast<void>(X))
#endif

/**
 * @brief Assertion logger name.
 */
#define EARENDIL_ASSERT_LOGGER "EarendilAssert"

/**
 * Debug only.
 * In C++26, use std::breakpoint.
 */
#if defined(EARENDIL_DEBUG)
	#if defined(__clang__)
		#if defined(__has_builtin) && __has_builtin(__builtin_debugtrap)
			#define BREAK_DEBUG() __builtin_debugtrap()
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

 /**
  * All build types.
  */
#define PANIC() std::terminate()

#if defined(__GNUC__) || defined(__GNUG__) || defined(__clang__)
	#define UNREACHEABLE() __builtin_unreachable()
#elif defined(_MSC_VER)
	#define UNREACHEABLE() __assume(0) // MSCVC unreachable compiler hint
#else
	#define UNREACHEABLE() PANIC()
#endif

/**
 * All build types
 */
#define ASSERT(x) do { \
	if (!(x)) \
	{ \
		BREAK_DEBUG(); \
		Earendil::Logger::GetLoggerInstance(EARENDIL_ASSERT_LOGGER)->critical("Assert failed at file {}:{} : '{}'", __FILE__, __LINE__, #x); \
		PANIC(); \
	} \
} while(0) \

#define ASSERT_COMPILE_TIME(x) do { \
	if (std::is_constant_evaluated()) \
	{ \
		if (!(x)) \
		{ \
			static_assert(false); \
		} \
	} \
} while(0) \


/**
 * All build types
 */
#define ASSERT_EQUAL(x, y) do { \
	if ((x) != (y)) \
	{ \
		BREAK_DEBUG(); \
		Earendil::Logger::GetLoggerInstance(EARENDIL_ASSERT_LOGGER)->critical("Assert failed at file {}:{} : {} == {}", __FILE__, __LINE__, #x, #y); \
		PANIC(); \
	} \
} while(0) \

 /**
  * All build types
  */
#define ASSERT_N_EQUAL(x, y) do { \
	if ((x) == (y)) \
	{ \
		BREAK_DEBUG(); \
		Earendil::Logger::GetLoggerInstance(EARENDIL_ASSERT_LOGGER)->critical("Assert failed at file {}:{} : {} != {}", __FILE__, __LINE__, #x, #y); \
		PANIC(); \
	} \
} while(0) \

/**
 * All build types 
 */
#define ASSERT_CALLED_ONCE() do { \
	static bool EARENDIL_executed{false}; \
	ASSERT_EQUAL(EARENDIL_executed, false); \
	EARENDIL_executed = true; \
} while(0)


/**
 * Debug only. 
 */
#if defined(EARENDIL_DEBUG)
#define ASSERT_DEBUG(x) ASSERT(x)
#else
#define ASSERT_DEBUG(x) NO_OP
#endif

/**
 * Debug only.
 */
#if defined(EARENDIL_DEBUG)
#define ASSERT_EQUAL_DEBUG(x, y) ASSERT_EQUAL((x), (y))
#else
#define ASSERT_EQUAL_DEBUG(x, y) NO_OP
#endif

#endif // EARENDIL_CORE_COMMON_ASSERTS_H
