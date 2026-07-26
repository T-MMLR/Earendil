#pragma once

#ifndef EARENDIL_CORE_COMMON_NON_MOVABLE_H
#define EARENDIL_CORE_COMMON_NON_MOVABLE_H

#include <type_traits>

namespace Earendil
{
	/*
	 * Prevents copy and move operations.
	 * 
	 * Has no data member and no virtual destructor/functions (standard layout and empty) : elligible for Empty Base Optimization (EBO).
	 * To benefit from EBO, don't use virtual inheritance.
	 * 
	 * EBO will be broken in case of multiple inheritance, with 2 (or more) base types being NonMovable, except if you use [[no_unique_address]] and composition.
	 * 
	 * How to use :
	 * 
	 * CASE 1 - Inheritance
	 * 
	 * class MyClass : private NonMovable
	 * {
	 *     ...
	 * }
	 * 
	 * If you need to use multiple inheritance with NonMovable, use the CRTP version :
	 * 
	 * class MyClassA : private NonMovableMultipleInheritance<MyClassA>
	 * {
	 *     ...
	 * }
	 * 
	 * class MyClassB : private NonMovableMultipleInheritance<MyClassB>
	 * {
	 *     ...
	 * }
	 * 
	 * class MyClassC : public MyClassA, public MyClassB
	 * {
	 *     ...
	 * }
	 * 
	 * Each base class will have its own unique NonMovableMultipleInheritance specialized base, EBO can be applied.
	 * 
	 * CASE 2 - Composition
	 * 
	 * class MyClass
	 * {
	 * private:
	 *     [[no_unique_address]] NonMovable NonMovableMemberTag;
	 * }
	 */
	class NonMovable
	{
	public:
		// Trivial default constructor and destructor, so that the class can be used as a base class without forcing derived classes to explicitly define them
		constexpr NonMovable() = default;
		constexpr ~NonMovable() = default;

		NonMovable(const NonMovable &) = delete;
		NonMovable& operator=(const NonMovable&) = delete;

		NonMovable(NonMovable&&) = delete;
		NonMovable& operator=(NonMovable&&) = delete;
	};

	template<typename T>
	class NonMovableMultipleInheritance : private NonMovable
	{ };

	// Check trivially constructible and destructible
	static_assert(std::is_trivially_default_constructible<NonMovable>{});
	static_assert(std::is_trivially_destructible<NonMovable>{});

	// Check non copyable
	static_assert(!std::is_trivially_copy_constructible<NonMovable>{});
	static_assert(!std::is_trivially_copy_assignable<NonMovable>{});

	// Check non movable
	static_assert(!std::is_trivially_move_constructible<NonMovable>{});
	static_assert(!std::is_trivially_move_assignable<NonMovable>{});
}

#endif // EARENDIL_CORE_COMMON_NON_MOVABLE_H