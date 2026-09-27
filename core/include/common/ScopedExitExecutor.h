#pragma once

#ifndef EARENDIL_CORE_COMMON_SCOPED_EXIT_EXECUTOR_H
#define EARENDIL_CORE_COMMON_SCOPED_EXIT_EXECUTOR_H

#include <common/CommonMacros.h> // CONCAT

#include <vector> // std::vector
#include <functional> // std::function
#include <type_traits> // std::conditional_t
#include <mutex> // std::mutex
#include <thread> // std::unique_lock

namespace Earendil
{
	// TODO : this is redundant with LifetimeToken, find a way to merge the two
	template<bool ThreadSafe=false>
	class ScopedExitExecutor final
	{
	public:
		~ScopedExitExecutor() noexcept;
		void AddCallback(std::function<void()>&& Callback);

	private:
		// TODO : In C++26, replace with std::copyable_function
		std::vector<std::function<void()>> OnScopeExitCallbacks{};
		// If the template variable ThreadSafe is true, a member variable std::mutex will be used for syncronizing access to callbacks and avoiding race conditions :
		// - in AddCallback (write access)
		// - in the destructor (read access)
		// If ThreadSafe is false, the type of the member variable will be std::monostate (an empty struct).
		// The C++ standard mandantes that sizeof(<any type>) has to be at least 1 byte, even if the type is an empty struct/class.
		// In that case, that would waste one byte of memory for each instance.
		// With the no_unique_address attribute, the compiler is allowed to optimize the memory layout of the class (non static member variables only) and not allocate any space for the CallbacksMutex member variable.
		// Note : the C++ reference states that this attribute is ignored by MSVC in C++20, we need to use [[msvc::no_unique_address]] instead
#if defined(_MSC_VER)
		[[msvc::no_unique_address]]
#else
		[[no_unique_address]]
#endif
		std::conditional_t<ThreadSafe, std::mutex, std::monostate> CallbacksMutex{};
	};

	template<>
	inline ScopedExitExecutor<true>::~ScopedExitExecutor() noexcept
	{
		std::unique_lock<std::mutex> lock{ CallbacksMutex };
		{
			for (std::function<void()>& callback : OnScopeExitCallbacks)
			{
				callback();
			}
		}
	}

	template<>
	inline ScopedExitExecutor<false>::~ScopedExitExecutor() noexcept
	{
		for (std::function<void()>& callback : OnScopeExitCallbacks)
		{
			callback();
		}
	}

	template<>
	inline void ScopedExitExecutor<true>::AddCallback(std::function<void()>&& Callback)
	{
		std::unique_lock<std::mutex> lock{ CallbacksMutex };
		OnScopeExitCallbacks.push_back(std::move(Callback));
	}

	template<>
	inline void ScopedExitExecutor<false>::AddCallback(std::function<void()>&& Callback)
	{
		OnScopeExitCallbacks.push_back(std::move(Callback));
	}

#define SCOPE_EXECUTE_FUNC(Func, ThreadSafe) \
	Earendil::ScopedExitExecutor<(ThreadSafe)> CONCAT(GENERATED_ScopeExitExecutor, __LINE__); \ // Kind of unique name
	CONCAT(GENERATED_ScopeExitExecutor, __LINE__).AddCallback([&]() { (Func)(); });

#define SCOPE_EXECUTE_THREAD_SAFE(Func, ThreadSafe) SCOPE_EXECUTE_FUNC(Func, true)
#define SCOPE_EXECUTE(Func, ThreadSafe) SCOPE_EXECUTE_FUNC(Func, false)
}

#endif // EARENDIL_CORE_COMMON_SCOPED_EXIT_EXECUTOR_H