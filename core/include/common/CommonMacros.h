#pragma once

#ifndef EARENDIL_CORE_COMMON_COMMON_MACROS_H
#define EARENDIL_CORE_COMMON_COMMON_MACROS_H

#if defined(EARENDIL_DEBUG)
	#if defined(__clang__)
		#define EARENDIL_DISABLE_OPTIMIZATION _Pragma(clang optimize off)
		#define EARENDIL_ENABLE_OPTIMIZATION _Pragma(clang optimize on)
	#elif defined(_MSC_VER)
		#define EARENDIL_DISABLE_OPTIMIZATION __pragma(optimize("",off))
		#define EARENDIL_ENABLE_OPTIMIZATION __pragma(optimize("",on))
	#elif defined(__GNUC__) || defined(__GNUG__)
		#define EARENDIL_DISABLE_OPTIMIZATION \
					_Pragma("GCC push_options") \
					_Pragma("GCC optimize (\"O0\")")
		#define EARENDIL_ENABLE_OPTIMIZATION __Pragma("GCC pop_options")
	#else
		#define EARENDIL_DISABLE_OPTIMIZATION
		#define EARENDIL_ENABLE_OPTIMIZATION
	#endif
#else
	#define EARENDIL_DISABLE_OPTIMIZATION
	#define EARENDIL_ENABLE_OPTIMIZATION
#endif

#define STRINGIFY_(S) #S
#define STRINGIFY(S) STRINGIFY_(S)
#define CONCAT_(L, R) L##R
#define CONCAT(L, R) CONCAT_(L, R)

#endif // EARENDIL_CORE_COMMON_COMMON_MACROS_H