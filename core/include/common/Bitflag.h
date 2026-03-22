#pragma once

#ifndef EARENDIL_CORE_COMMON_BITFLAG_H
#define EARENDIL_CORE_COMMON_BITFLAG_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_PLATFORM_<...>, EARENDIL_DEBUG

#include <type_traits> // std::underlying_type_t, std::is_enum_v, std::false_type, std::true_type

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

#define ENUM_BITFLAG_OPERATORS(enum_type) \
	static_assert(std::is_enum_v<enum_type>); \
	template<> \
	struct Earendil::IsBitFlag<enum_type> : public std::true_type \
	{ }; \
	static_assert(Earendil::BitFlag<enum_type>);
	// constexpr enum_type& operator|=(enum_type& L, enum_type R) { return L = static_cast<enum_type>(static_cast<std::underlying_type_t<enum_type>>(L) | static_cast<std::underlying_type_t<enum_type>>(R)); } \
	// constexpr enum_type& operator&=(enum_type& L, enum_type R) { return L = static_cast<enum_type>(static_cast<std::underlying_type_t<enum_type>>(L) & static_cast<std::underlying_type_t<enum_type>>(R)); } \
	// constexpr enum_type& operator^=(enum_type& L, enum_type R) { return L = static_cast<enum_type>(static_cast<std::underlying_type_t<enum_type>>(L) ^ static_cast<std::underlying_type_t<enum_type>>(R)); } \
	// constexpr enum_type operator|(enum_type L, enum_type R) { return static_cast<enum_type>(static_cast<std::underlying_type_t<enum_type>>(L) | static_cast<std::underlying_type_t<enum_type>>(R)); } \
	// constexpr enum_type operator&(enum_type L, enum_type R) { return static_cast<enum_type>(static_cast<std::underlying_type_t<enum_type>>(L) & static_cast<std::underlying_type_t<enum_type>>(R)); } \
	// constexpr enum_type operator^(enum_type L, enum_type R) { return static_cast<enum_type>(static_cast<std::underlying_type_t<enum_type>>(L) ^ static_cast<std::underlying_type_t<enum_type>>(R)); } \
	// constexpr bool operator!(enum_type E) { return !static_cast<std::underlying_type_t<enum_type>>(E); } \
	// constexpr enum_type operator~(enum_type E) { return static_cast<enum_type>(~static_cast<std::underlying_type_t<enum_type>>(E)); } \

#endif // EARENDIL_CORE_COMMON_BITFLAG_H