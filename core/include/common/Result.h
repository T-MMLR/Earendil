#pragma once

#ifndef EARENDIL_CORE_COMMON_RESULT_H
#define EARENDIL_CORE_COMMON_RESULT_H

#include <variant> // std::variant
#include <optional> // std::optional
#include <utility> // std::move, std::forward
#include <cstddef> // std::size_t
#include <functional> // std::invoke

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

		// Allow "covariant" initializations through converting constructors
		template<typename OtherValidT>
		/* implicit */ constexpr Result(const Result<OtherValidT, ErrorT>& Other) noexcept : Variant(Other.IsValid()
			? std::variant<Valid<ValidT>, Error<ErrorT>>(Valid<ValidT>(Other.ValidValue()))
			: std::variant<Valid<ValidT>, Error<ErrorT>>(Error<ErrorT>(Other.ErrorValue())))
		{}

		template<typename OtherValidT>
		/* implicit */ constexpr Result(Result<OtherValidT, ErrorT>&& Other) noexcept : Variant(Other.IsValid()
			? std::variant<Valid<ValidT>, Error<ErrorT>>(Valid<ValidT>(std::move(Other).ValidValue()))
			: std::variant<Valid<ValidT>, Error<ErrorT>>(Error<ErrorT>(std::move(Other).ErrorValue())))
		{}

		// Copy ctor
		constexpr Result(const Result& Other) : Variant{ Other.Variant } {}
		// Copy assignment operator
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
		[[nodiscard]] inline Result<ValidT, ErrorT>& ThenIfError(std::function<void(const ErrorT&)> Func) const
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
				std::invoke(Func, std::get<Valid<ValidT>>(Variant).Value);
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
		[[nodiscard]] constexpr inline ErrorT ErrorValue() const& { return Optional.value().Value; }
		[[nodiscard]] constexpr inline ErrorT&& ErrorValue() const&& { return std::move(Optional.value().Value); }

		template<typename F>
		inline const EmptyResult<ErrorT>& ThenIfError(F&& Func) const
		{
			if (IsError())
			{
				std::invoke(std::forward<F>(Func), Optional.value().Value);
			}
			return *this; 
		}
	};
}

#endif // EARENDIL_CORE_COMMON_RESULT_H