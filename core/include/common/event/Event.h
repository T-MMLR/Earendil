#pragma once

#ifndef EARENDIL_CORE_COMMON_EVENT_EVENT_H
#define EARENDIL_CORE_COMMON_EVENT_EVENT_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Result.h> // EmptyResult
#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/NonCopyable.h> // NonCopyable

#include <functional> // std::function
#include <vector> // std::vector
#include <utility> // std:forward
#include <memory> // std::shared_ptr, std::weak_ptr, std::make_shared
#include <string> // std::string
#include <algorithm> // std::remove_if
#include <mutex> // std::mutex, std::scope_lock
#include <cstddef> // std::size_t

namespace Earendil
{
	class EventBase;

	// NonCopyable to avoid destructor being called during copies, calling RemoveCallback when it's not the intended behavior
	struct EARENDIL_API CallbackToken : public Earendil::NonCopyable
	{
	public:
		// Automatically unregisters callback by calling RemoveCallback
		~CallbackToken();
		explicit CallbackToken(std::size_t CallbackID, EventBase& AssociatedEventRef, std::shared_ptr<bool> Validity) : CallbackUniqueID{ CallbackID }, AssociatedEvent{ &AssociatedEventRef }, ValiditySharedFlag{ Validity }
		{
		}

		// TODO : move constructor and move assignment operator
		CallbackToken(CallbackToken&&) noexcept = default;
		CallbackToken &operator=(CallbackToken&&) noexcept = default;

		bool IsValid() const;
		[[nodiscard]] Earendil::EmptyResult<std::string> RemoveCallback();
		std::size_t GetCallbackUniqueID() const;

	private:
		std::size_t CallbackUniqueID;
		EventBase *AssociatedEvent;
		std::weak_ptr<bool> ValiditySharedFlag;
	};

	class EARENDIL_API EventBase
	{
	public:
		virtual ~EventBase() = default;
		[[nodiscard]] virtual Earendil::EmptyResult<std::string> RemoveCallback(CallbackToken& Token) = 0;
	};
		
	template<typename... ArgsT>
	class Event final : public EventBase
	{
	public:
		// In C++26, use std::function_ref
		using CallbackType = std::function<void(ArgsT...)>;

		virtual ~Event() override;

		[[nodiscard]] virtual Earendil::EmptyResult<std::string> RemoveCallback(CallbackToken& Token) override;

		CallbackToken AddCallback(CallbackType Callback);

		void Broadcast(ArgsT&&... Args);

		bool HasAnyCallback() const;

	private:
		struct CallbackData
		{
		public:
			CallbackType Callback;
			std::size_t CallbackUniqueID;
		};

		std::size_t NextCallbackUniqueID{ 0 };
		std::vector<CallbackData> Callbacks{};
		// The mutex has to be mutable so that it can be locked from const methods, such as HasAnyCallback
		mutable std::mutex CallbacksMutex;
		std::shared_ptr<bool> ValiditySharedFlag;
	};


	template<typename... ArgsT>
	inline Event<ArgsT...>::~Event()
	{
		ASSERT_N_EQUAL(ValiditySharedFlag, nullptr);
		if (ValiditySharedFlag)
		{
			*ValiditySharedFlag.get() = false;
		}
	}

	template<typename... ArgsT>
	inline Earendil::EmptyResult<std::string> Event<ArgsT...>::RemoveCallback(CallbackToken& Token)
	{
		using namespace std::string_literals;

		if (!Token.IsValid())
		{
			return Error("CallbackToken is already invalid, can not remove associated callback."s);
		}

		std::scoped_lock callbacks_lock{ CallbacksMutex };
		{

			std::size_t num_removed{ std::erase_if(Callbacks, [UniqueID = Token.GetCallbackUniqueID()](const CallbackData &c) -> bool {
				return c.CallbackUniqueID == UniqueID;
			}) };

			if (num_removed == 0)
			{
				return Error("Could not remove callback because CallbackToken unique ID was not found."s);
			}
			else if (num_removed > 1)
			{
				return Error("Several callbacks were found with the same ID as the CallbackToken."s);
			}
			return {};

		}
	}

	template<typename... ArgsT>
	inline CallbackToken Event<ArgsT...>::AddCallback(CallbackType Callback)
	{
		std::scoped_lock callbacks_lock{ CallbacksMutex };

		// Lazily create the shared flag
		if (ValiditySharedFlag == nullptr)
		{
			ValiditySharedFlag = std::make_shared<bool>(true);
		}

		std::size_t callback_id{ NextCallbackUniqueID++ };
		Callbacks.emplace_back(Callback, callback_id);
		return CallbackToken(callback_id, *this, ValiditySharedFlag);
	}

	template<typename... ArgsT>
	inline void Event<ArgsT...>::Broadcast(ArgsT&&... Args)
	{
		if (!HasAnyCallback())
		{
			return;
		}

		// Copy the vector in case a callback modifies bindings during broadcast
		std::vector<CallbackData> callbacks_copy{};
		{
			std::scoped_lock callbacks_lock{ CallbacksMutex };
			callbacks_copy = Callbacks;
		}

		for (const CallbackData& callback : callbacks_copy) {
			callback.Callback(std::forward<ArgsT>(Args)...);
		}
	}

	template<typename... ArgsT>
	inline bool Event<ArgsT...>::HasAnyCallback() const
	{
		std::scoped_lock callbacks_lock{ CallbacksMutex };
		return !Callbacks.empty();
	}

}

#endif // EARENDIL_CORE_COMMON_EVENT_EVENT_H