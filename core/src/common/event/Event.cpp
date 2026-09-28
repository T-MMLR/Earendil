#include <common/event/Event.h>

#include <limits> // std::numeric_limits
#include <tuple> // std::ignore

using namespace Earendil;

// This is just a specific value to help identify manually removed callbacks
// It isn't a constant exposed on the public part of the API. When manually removing the callback using CallbackToken::RemoveCallback,
// the weak_ptr is reset, and that's what gets tested during validity checks. Changing the value of the callback ID is useless and only done to help debugging (as a hint).
static constexpr std::size_t INVALID_REMOVED_CALLBACK_ID{ std::numeric_limits<std::size_t>::max() };

CallbackToken::~CallbackToken()
{
	// TODO : log error
	std::ignore = RemoveCallback();
}

bool CallbackToken::IsValid() const
{
	// We don't actually check if the callback ID corresponds to an existing callback
	return AssociatedEvent != nullptr && !ValiditySharedFlag.expired();
}

EmptyResult<std::string> CallbackToken::RemoveCallback()
{
	using namespace std::string_literals;

	if (!IsValid())
	{
		if (CallbackUniqueID == INVALID_REMOVED_CALLBACK_ID)
		{
			return Error("Can not remove callback : token is invalid (RemoveCallback already called)."s);
		}
		return Error("Can not remove callback : token is invalid."s);
	}

	if (std::shared_ptr<bool> event{ ValiditySharedFlag.lock() })
	{
		EmptyResult<std::string> result{ AssociatedEvent->RemoveCallback(*this) };
		if (result.IsValid())
		{
			AssociatedEvent = nullptr;
			CallbackUniqueID = INVALID_REMOVED_CALLBACK_ID;
			ValiditySharedFlag.reset();
		}
		return result;
	}
	else
	{
		return Error("Can not remove callback : Event is no longer valid or nullptr."s);
	}
}

std::size_t CallbackToken::GetCallbackUniqueID() const
{
	return CallbackUniqueID;
}
