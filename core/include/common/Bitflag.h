#pragma once

#ifndef EARENDIL_CORE_COMMON_BITFLAG_H
#define EARENDIL_CORE_COMMON_BITFLAG_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_PLATFORM_<...>, EARENDIL_DEBUG
#include <common/Asserts.h> // ASSERT

#include <type_traits> // std::underlying_type_t, std::is_enum_v, std::false_type, std::true_type, std::make_unsigned_t
#include <utility> // std::to_underlying, std::underlying_type_t
#include <bit> // std::popcount

namespace Earendil
{
	// Generic, unspecialized version 
	template<typename T>
	struct IsBitFlag : public std::false_type
	{};

	template<typename T>
	inline constexpr bool IsBitFlag_v = IsBitFlag<T>::value;

	template<typename T>
	concept BitFlag = IsBitFlag_v<T> && std::is_enum_v<T>;
}

template<Earendil::BitFlag T>
constexpr T& operator|=(T& L, T R) { return L = static_cast<T>(static_cast<std::underlying_type_t<T>>(L) | static_cast<std::underlying_type_t<T>>(R)); }

template<Earendil::BitFlag T>
constexpr T& operator&=(T& L, T R) { return L = static_cast<T>(static_cast<std::underlying_type_t<T>>(L) & static_cast<std::underlying_type_t<T>>(R)); }

template<Earendil::BitFlag T>
constexpr T& operator^=(T& L, T R) { return L = static_cast<T>(static_cast<std::underlying_type_t<T>>(L) ^ static_cast<std::underlying_type_t<T>>(R)); }

template<Earendil::BitFlag T>
constexpr T operator|(T L, T R) { return static_cast<T>(static_cast<std::underlying_type_t<T>>(L) | static_cast<std::underlying_type_t<T>>(R)); }

template<Earendil::BitFlag T>
constexpr T operator&(T L, T R) { return static_cast<T>(static_cast<std::underlying_type_t<T>>(L) & static_cast<std::underlying_type_t<T>>(R)); }

template<Earendil::BitFlag T>
constexpr T operator^(T L, T R) { return static_cast<T>(static_cast<std::underlying_type_t<T>>(L) ^ static_cast<std::underlying_type_t<T>>(R)); }

template<Earendil::BitFlag T>
constexpr bool operator!(T E) { return !static_cast<std::underlying_type_t<T>>(E); }

template<Earendil::BitFlag T>
constexpr T operator~(T E) { return static_cast<T>(~static_cast<std::underlying_type_t<T>>(E)); }

template<Earendil::BitFlag T>
constexpr int FlagsSetCount(T Value)
{
	return std::popcount(std::make_unsigned_t<std::underlying_type_t<T>>(std::to_underlying(Value)));
}

template<Earendil::BitFlag T>
constexpr bool IsSingleFlagSet(T Value)
{
	return FlagsSetCount(Value) == 1;
}

template<Earendil::BitFlag T>
constexpr bool HasFlag(T Value, T SingleFlag)
{
	ASSERT(IsSingleFlagSet(SingleFlag));

	return std::to_underlying(Value) & std::to_underlying(SingleFlag);
}

template<Earendil::BitFlag T>
constexpr bool HasFlag(std::underlying_type_t<T> Value, T SingleFlag)
{
	ASSERT(IsSingleFlagSet(SingleFlag));

	return Value & std::to_underlying(SingleFlag);
}

// TODO : add helper functions to count number of flags, test if flag is enabled, cast to underlying type

// Place in global namespace
#define ENUM_BITFLAG_OPERATORS(enum_type) \
	static_assert(std::is_enum_v<enum_type>); \
	template<> \
	struct Earendil::IsBitFlag<enum_type> : public std::true_type \
	{ }; \
	static_assert(Earendil::BitFlag<enum_type>);
	// This is the old way of doing it, provide an operator overload. Works if macro is placed within namespace
	// constexpr enum_type& operator|=(enum_type& L, enum_type R) { return L = static_cast<enum_type>(static_cast<std::underlying_type_t<enum_type>>(L) | static_cast<std::underlying_type_t<enum_type>>(R)); } \
	// constexpr enum_type& operator&=(enum_type& L, enum_type R) { return L = static_cast<enum_type>(static_cast<std::underlying_type_t<enum_type>>(L) & static_cast<std::underlying_type_t<enum_type>>(R)); } \
	// constexpr enum_type& operator^=(enum_type& L, enum_type R) { return L = static_cast<enum_type>(static_cast<std::underlying_type_t<enum_type>>(L) ^ static_cast<std::underlying_type_t<enum_type>>(R)); } \
	// constexpr enum_type operator|(enum_type L, enum_type R) { return static_cast<enum_type>(static_cast<std::underlying_type_t<enum_type>>(L) | static_cast<std::underlying_type_t<enum_type>>(R)); } \
	// constexpr enum_type operator&(enum_type L, enum_type R) { return static_cast<enum_type>(static_cast<std::underlying_type_t<enum_type>>(L) & static_cast<std::underlying_type_t<enum_type>>(R)); } \
	// constexpr enum_type operator^(enum_type L, enum_type R) { return static_cast<enum_type>(static_cast<std::underlying_type_t<enum_type>>(L) ^ static_cast<std::underlying_type_t<enum_type>>(R)); } \
	// constexpr bool operator!(enum_type E) { return !static_cast<std::underlying_type_t<enum_type>>(E); } \
	// constexpr enum_type operator~(enum_type E) { return static_cast<enum_type>(~static_cast<std::underlying_type_t<enum_type>>(E)); } \

#endif // EARENDIL_CORE_COMMON_BITFLAG_H