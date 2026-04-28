#include <service/LifetimeToken.h>

#include <common/Asserts.h> // ASSERT_N_EQUAL

using namespace Earendil::Service;

LifetimeToken::LifetimeToken(std::string DebugName) noexcept
#if defined(EARENDIL_DEBUG)
	: DebugInfo(std::move(DebugName))
#endif

{
}

Earendil::Service::LifetimeToken::LifetimeToken(const void* DebugOwner) noexcept
#if defined(EARENDIL_DEBUG)
	: DebugInfo(DebugOwner)
#endif
{
}

LifetimeToken::~LifetimeToken() noexcept
{
	for (const DeletionCallback& callback : DeletionCallbacks)
	{
		ASSERT_N_EQUAL(callback, nullptr);
		callback();
	}
}

void LifetimeToken::AddDeletionCallback(DeletionCallback Callback)
{
	ASSERT_N_EQUAL(Callback, nullptr);

	DeletionCallbacks.push_back(std::move(Callback));
}

std::shared_ptr<LifetimeToken> Earendil::Service::LifetimeToken::Create() noexcept
{
	return std::make_shared<LifetimeToken>();
}
