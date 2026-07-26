#pragma once

#ifndef EARENDIL_CORE_COMMON_NON_COPYABLE_H
#define EARENDIL_CORE_COMMON_NON_COPYABLE_H

#include <type_traits>

namespace Earendil
{
	/*
	 * Prevents move operations.
	 *
	 * Has no data member and no virtual destructor/functions (standard layout and empty) : elligible for Empty Base Optimization (EBO).
	 * To benefit from EBO, don't use virtual inheritance.
	 * 
	 * EBO will be broken in case of multiple inheritance, with 2 (or more) base types being NonCopyable, except if you use [[no_unique_address]] and composition.
	 * 
	 * How to use :
	 * 
	 * CASE 1 - Inheritance
	 * 
	 * class MyClass : private NonCopyable
	 * {
	 *     ...
	 * }
	 * 
	 * If you need to use multiple inheritance with NonCopyable, use the CRTP version :
	 * 
	 * class MyClassA : private NonCopyableMultipleInheritance<MyClassA>
	 * {
	 *     ...
	 * }
	 * 
	 * class MyClassB : private NonCopyableMultipleInheritance<MyClassB>
	 * {
	 *     ...
	 * }
	 * 
	 * class MyClassC : public MyClassA, public MyClassB
	 * {
	 *     ...
	 * }
	 * 
	 * Each base class will have its own unique NonCopyableMultipleInheritance specialized base, EBO can be applied.
	 * 
	 * CASE 2 - Composition
	 * 
	 * class MyClass
	 * {
	 * private:
	 *     [[no_unique_address]] NonCopyable NonCopyableMemberTag;
	 * }
	 */
	class NonCopyable
	{
	public:
		// Trivial default constructor and destructor, so that the class can be used as a base class without forcing derived classes to explicitly define them
		constexpr NonCopyable() = default;
		constexpr ~NonCopyable() = default;

		NonCopyable(const NonCopyable&) = delete;
		NonCopyable& operator=(const NonCopyable&) = delete;

		// Default implemented move operations
		NonCopyable(NonCopyable&&) = default;
		NonCopyable& operator=(NonCopyable&&) = default;
	};

	template<typename T>
	class NonCopyableMultipleInheritance : private NonCopyable
	{ };

	// Check trivially constructible and destructible
	static_assert(std::is_trivially_default_constructible<NonCopyable>{});
	static_assert(std::is_trivially_destructible<NonCopyable>{});

	// Check non copyable
	static_assert(!std::is_trivially_copy_constructible<NonCopyable>{});
	static_assert(!std::is_trivially_copy_assignable<NonCopyable>{});

	// Check movable
	static_assert(std::is_trivially_move_constructible<NonCopyable>{});
	static_assert(std::is_trivially_move_assignable<NonCopyable>{});
}

#endif // EARENDIL_CORE_COMMON_NON_COPYABLE_H