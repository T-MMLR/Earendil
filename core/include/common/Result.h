#pragma once

#ifndef EARENDIL_CORE_COMMON_RESULT_H
#define EARENDIL_CORE_COMMON_RESULT_H

#include <variant> // std::variant
#include <optional> // std::optional
#include <utility> // std::move, std::in_place_index
#include <cstddef> // std::size_t
#include <functional> // std::invoke, std::function

#include <iostream> // std::cout

namespace Earendil
{
	template<typename T>
	class Valid final {
	public:
		explicit constexpr Valid(T ValidValue) : Value{ std::move(ValidValue) } {}

		constexpr Valid(const Valid &Other) : Value{ Other.Value } {}
		constexpr Valid& operator=(const Valid& Other) {
			Value = Other.Value;
			return *this;
		}

		T Value;
	};

	template<typename T>
	class Error final {
	public:
		explicit constexpr Error(T ErrorValue) : Value{ std::move(ErrorValue) } {}

		constexpr Error(const Error &Other) : Value{ Other.Value } {}
		constexpr Error& operator=(const Error& Other) {
			Value = Other.Value;
			return *this;
		}

		T Value;
	};

	template<typename ValidT, typename ErrorT>
	class Result final
	{
	private:
		std::variant<Valid<ValidT>, Error<ErrorT>> Variant;

	public:
		/* implicit */ constexpr Result(Valid<ValidT> ValidValue) : Variant { std::move(ValidValue) }
		{}
		/* implicit */ constexpr Result(Error<ErrorT> ErrorValue) : Variant{ std::move(ErrorValue) }
		{}

		constexpr Result(const Result &Other) : Variant{ Other.Variant } {}
		constexpr Result& operator=(const Result& Other) {
			Variant = Other.Variant;
			return *this;
		}

		constexpr Result(Result&& Other) noexcept : Variant{ std::move(Other.Variant) } {}

		constexpr inline bool IsValid() const { return std::holds_alternative<Valid<ValidT>>(Variant); }
		constexpr inline bool IsError() const { return std::holds_alternative<Error<ErrorT>>(Variant); }
		[[nodiscard]] constexpr inline ValidT ValidValue() const & { return std::get<Valid<ValidT>>(Variant).Value; }
		[[nodiscard]] constexpr inline ErrorT ErrorValue() const & { return std::get<Error<ErrorT>>(Variant).Value; }
		[[nodiscard]] constexpr inline ValidT&& ValidValue()&& { return std::move(std::get<Valid<ValidT>>(std::move(Variant)).Value); }
		[[nodiscard]] constexpr inline ErrorT&& ErrorValue()&& { return std::move(std::get<Error<ErrorT>>(std::move(Variant)).Value); }
		[[nodiscard]]  inline Result<ValidT, ErrorT>& ThenIfError(std::function<void(const ErrorT&)> Func) const
		{
			if (IsError())
			{
				std::invoke(Func, std::get<Error<ErrorT>>(Variant).Value);
			}
			return *this;
		}
		[[nodiscard]] inline Result<ValidT, ErrorT>& ThenIfValid(std::function<void(const ValidT&)> Func) const
		{
			if (IsValid())
			{
				std::invoke(Func, std::get<Error<ValidT>>(Variant).Value);
			}
			return *this;
		}
	};

	template<typename ErrorT>
	class EmptyResult final
	{
	private:
		std::optional<Error<ErrorT>> Optional;

	public:
		/* implicit */ constexpr EmptyResult() : Optional{ std::nullopt }
		{}
		/* implicit */ constexpr EmptyResult(Error<ErrorT> ErrorValue) : Optional{ std::move(ErrorValue) }
		{}

		constexpr inline bool IsValid() const { return !Optional.has_value(); }
		constexpr inline bool IsError() const { return !IsValid(); }
		[[nodiscard]] constexpr inline ErrorT ErrorValue() const &{ return Optional.value().Value; }
		[[nodiscard]] constexpr inline ErrorT&& ErrorValue() const &&{ return std::move(Optional.value().Value); }
		inline EmptyResult<ErrorT>& ThenIfError(std::function<void(const ErrorT&)> Func) const
		{
			if (IsError())
			{
				std::invoke(Func, Optional.value());
			}
			return *this; 
		}
	};
}

#endif // EARENDIL_CORE_COMMON_RESULT_H