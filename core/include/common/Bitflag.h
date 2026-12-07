#pragma once

#ifndef EARENDIL_CORE_COMMON_BITFLAG_H
#define EARENDIL_CORE_COMMON_BITFLAG_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_PLATFORM_<...>, EARENDIL_DEBUG
#include <common/Asserts.h> // ASSERT

#include <type_traits> // std::underlying_type_t, std::is_enum_v, std::false_type, std::true_type, std::make_unsigned_t, std::is_unsigned_v
#include <utility> // std::to_underlying
#include <bit> // std::popcount, std::has_single_bit

namespace Earendil
{
	// Generic, unspecialized version 
	template<typename T>
	struct IsBitFlag : public std::false_type
	{};

	template<typename T>
	inline constexpr bool IsBitFlag_v = IsBitFlag<T>::value;

	// Must be unsigned to quanrantee safe bitwise operations and correct use of std::popcount
	template<typename T>
	concept BitFlag = IsBitFlag_v<T> && std::is_enum_v<T> && std::is_unsigned_v<std::underlying_type_t<T>>;
}

template<Earendil::BitFlag T>
constexpr T& operator|=(T& L, T R) noexcept { return L = static_cast<T>(std::to_underlying(L) | std::to_underlying(R)); }

template<Earendil::BitFlag T>
constexpr T& operator&=(T& L, T R) noexcept { return L = static_cast<T>(std::to_underlying(L) & std::to_underlying(R)); }

template<Earendil::BitFlag T>
constexpr T& operator^=(T& L, T R) noexcept { return L = static_cast<T>(std::to_underlying(L) ^ std::to_underlying(R)); }

template<Earendil::BitFlag T>
constexpr T operator|(T L, T R) noexcept { return static_cast<T>(std::to_underlying(L) | std::to_underlying(R)); }

template<Earendil::BitFlag T>
constexpr T operator&(T L, T R) noexcept { return static_cast<T>(std::to_underlying(L) & std::to_underlying(R)); }

template<Earendil::BitFlag T>
constexpr T operator^(T L, T R) noexcept { return static_cast<T>(std::to_underlying(L) ^ std::to_underlying(R)); }

template<Earendil::BitFlag T>
constexpr bool operator!(T E) noexcept { return !std::to_underlying(E); }

template<Earendil::BitFlag T>
constexpr T operator~(T E) noexcept { return static_cast<T>(~std::to_underlying(E)); }


template<Earendil::BitFlag T>
constexpr int FlagsCount(T Value) noexcept
{
	// Requires unsigned integers
	return std::popcount(std::make_unsigned_t<std::underlying_type_t<T>>(std::to_underlying(Value)));
}

template<Earendil::BitFlag T>
constexpr int FlagsCount(std::make_unsigned_t<std::underlying_type_t<T>> Value) noexcept
{
	// Requires unsigned integers
	return std::popcount(Value);
}

template<Earendil::BitFlag T>
constexpr int HasAnyFlagSet(T Value) noexcept
{
	return std::make_unsigned_t<std::underlying_type_t<T>>(std::to_underlying(Value)) != std::make_unsigned_t < std::underlying_type_t<T>>(0);
}

template<Earendil::BitFlag T>
constexpr int HasAnyFlagSet(std::make_unsigned_t<std::underlying_type_t<T>> Value) noexcept
{
	return Value != std::make_unsigned_t < std::underlying_type_t<T>>(0);
}

template<Earendil::BitFlag T>
constexpr bool IsSingleFlagSet(T Value) noexcept
{
	// Requires unsigned integers
	return std::has_single_bit(std::make_unsigned_t<std::underlying_type_t<T>>(Value)); // Alternative implementation : FlagsCount(Value) == 1;
}

template<Earendil::BitFlag T>
constexpr bool IsSingleFlagSet(std::make_unsigned_t<std::underlying_type_t<T>> Value) noexcept
{
	// Requires unsigned integers
	return std::has_single_bit(Value); // Alternative implementation : FlagsCount(Value) == 1;
}

template<Earendil::BitFlag T>
constexpr bool HasFlag(T Value, T SingleFlag) noexcept
{
	ASSERT(IsSingleFlagSet(SingleFlag));

	return std::to_underlying(Value) & std::to_underlying(SingleFlag);
}

template<Earendil::BitFlag T>
constexpr bool HasFlag(std::underlying_type_t<T> Value, T SingleFlag) noexcept
{
	ASSERT(IsSingleFlagSet(SingleFlag));

	return Value & std::to_underlying(SingleFlag);
}

template<Earendil::BitFlag T>
constexpr std::underlying_type_t<T> EnableFlag(std::underlying_type_t<T> Value, T SingleFlag) noexcept
{
	ASSERT(IsSingleFlagSet(SingleFlag));

	return Value | std::to_underlying(SingleFlag);
}

template<Earendil::BitFlag T>
constexpr std::underlying_type_t<T> DisableFlag(std::underlying_type_t<T> Value, T SingleFlag) noexcept
{
	ASSERT(IsSingleFlagSet(SingleFlag));

	return Value & ~std::to_underlying(SingleFlag);
}

template<Earendil::BitFlag T, typename V>
constexpr const V& FlagSelect(std::underlying_type_t<T> Value, T FlagToTest, const V& ValueIfTrue, const V& ValueIfFalse) noexcept
{
	return HasFlag(Value, FlagToTest) ? ValueIfTrue : ValueIfFalse;
}

// Place in global namespace
#define ENUM_BITFLAG_OPERATORS(enum_type) \
	static_assert(std::is_enum_v<enum_type>); \
	template<> \
	struct Earendil::IsBitFlag<enum_type> : public std::true_type \
	{ }; \
	static_assert(Earendil::BitFlag<enum_type>);

#endif // EARENDIL_CORE_COMMON_BITFLAG_H