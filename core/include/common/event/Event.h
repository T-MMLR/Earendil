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
#include <memory> // std::shared_ptr, std::weak_ptr, std::enable_shared_from_this
#include <string> // std::string
#include <algorithm> // std::remove_if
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
		explicit CallbackToken(std::size_t CallbackID, std::shared_ptr<EventBase> AssociatedEventPointer) : CallbackUniqueID{ CallbackID }, AssociatedEvent{ AssociatedEventPointer }
		{ 
			ASSERT_N_EQUAL(AssociatedEventPointer, nullptr);
		}

		bool IsValid() const;
		[[nodiscard]] Earendil::EmptyResult<std::string> RemoveCallback();

	private:
		std::size_t CallbackUniqueID;
		std::weak_ptr<EventBase> AssociatedEvent;
	};

	class EARENDIL_API EventBase
	{
	public:
		virtual ~EventBase() = default;
		[[nodiscard]] virtual Earendil::EmptyResult<std::string> RemoveCallback(CallbackToken& Token) = 0;
	};
		
	template<typename... ArgsT>
	class Event final : public EventBase, std::enable_shared_from_this<Event<ArgsT...>>
	{
	public:
		// In C++26, use std::function_ref
		using CallbackType = std::function<void(ArgsT...)>;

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
	};


	template<typename... ArgsT>
	inline Earendil::EmptyResult<std::string> Event<ArgsT...>::RemoveCallback(CallbackToken& Token)
	{
		using namespace std::string_literals;

		if (!Token.IsValid())
		{
			return Error("CallbackToken is already invalid, can not remove associated callback."s);
		}

		std::size_t num_removed{ std::erase_if(Callbacks, [UniqueID = Token.CallbackUniqueID](const CallbackData &c) -> bool {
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

	template<typename... ArgsT>
	inline CallbackToken Event<ArgsT...>::AddCallback(CallbackType Callback)
	{
		std::size_t callback_id{ NextCallbackUniqueID++ };
		Callbacks.emplace(Callback, callback_id);
		return CallbackToken(callback_id, this->shared_from_this());
	}

	template<typename... ArgsT>
	inline void Event<ArgsT...>::Broadcast(ArgsT&&... Args)
	{
		// Copy the vector in case a callback modifies bindings during broadcast
		std::vector<CallbackType> callbacks_copy{ Callbacks };
		for (const CallbackData& callback : callbacks_copy) {
			callback(std::forward<ArgsT>(Args)...);
		}
	}

	template<typename... ArgsT>
	inline bool Event<ArgsT...>::HasAnyCallback() const
	{
		return Callbacks.empty();
	}

}

#endif // EARENDIL_CORE_COMMON_EVENT_EVENT_H