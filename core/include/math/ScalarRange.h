#pragma once

#ifndef EARENDIL_CORE_MATH_SCALAR_RANGE_H
#define EARENDIL_CORE_MATH_SCALAR_RANGE_H

#include <type_traits> // std::decay, std::conditional, std::is_arithmetic_v, std::is_floating_point_v
#include <cstdint> // std::uint8_t
#include <cmath> // std::isnan
#include <functional> // std::greater_equal, std::greater, std::less_equal, std::less

namespace Earendil::Math
{
	enum class RangeEndPoint : std::uint32_t
	{
		INCLUSIVE,
		EXCLUSIVE
	};

	template<typename T> requires std::is_arithmetic_v<T>
	constexpr bool IsNaN(T Value)
	{
#if defined(__cpp_lib_constexpr_math) && __cpp_lib_constexpr_math >= 202306L
		return std::isnan(Value);
#else
		return Value != Value;
#endif
	}

	/**
	 * @brief Represents a scalar interval/range.
	 * @tparam T The type of scalar value (must be arithmetic type).
	 * @tparam MinValue The lower bound of the interval.
	 * @tparam MinValueEndPoint The open-ness of the lower interval bound.
	 * @tparam MaxValue The higher bound of the interval.
	 * @tparam MaxValueEndPoint The open-ness of the higher interval bound.
	 */
	template <typename T, std::decay_t<T> MinValue, RangeEndPoint MinValueEndPoint, std::decay_t<T> MaxValue, RangeEndPoint MaxValueEndPoint>
	requires std::is_arithmetic_v<T>
	struct ScalarRange
	{
	public:
		using Type = std::decay_t<T>;
		using CmpTypeLow = std::conditional_t<MinValueEndPoint == RangeEndPoint::INCLUSIVE, std::greater_equal<Type>, std::greater<Type>>;
		using CmpTypeHigh = std::conditional_t<MaxValueEndPoint == RangeEndPoint::INCLUSIVE, std::less_equal<Type>, std::less<Type>>;
		static constexpr const Type LowBound{ MinValue };
		static constexpr const RangeEndPoint LowBoundEndPoint{ MinValueEndPoint };
		static constexpr const Type HighBound{ MaxValue };
		static constexpr const RangeEndPoint HighBoundEndPoint{ MaxValueEndPoint };

		// Storage of the value
		Type Value;

	public:
		constexpr ScalarRange(const T& Input) : Value{ Input }
		{
		}

		constexpr bool IsValid() const
		{
			return CmpTypeLow{}(Value, LowBound) && CmpTypeHigh{}(Value, HighBound);
		}

		static_assert(LowBound < HighBound, "The interval must be valid.");
		static_assert(!std::is_floating_point_v<Type> || (!IsNaN(LowBound) && !IsNaN(HighBound)), "When using floating point numbers, please ensure all bounds are valid numbers.");
	};
	
	// Closed interval
	template <typename T, std::decay_t<T> MinValue, std::decay_t<T> MaxValue>
	struct ScalarRangeInclusive : public ScalarRange<T, MinValue, RangeEndPoint::INCLUSIVE, MaxValue, RangeEndPoint::INCLUSIVE>
	{

	};

	// Open interval
	template <typename T, std::decay_t<T> MinValue, std::decay_t<T> MaxValue>
	struct ScalarRangeExclusive : public ScalarRange<T, MinValue, RangeEndPoint::EXCLUSIVE, MaxValue, RangeEndPoint::EXCLUSIVE>
	{

	};
}

#endif // EARENDIL_CORE_MATH_SCALAR_RANGE_H