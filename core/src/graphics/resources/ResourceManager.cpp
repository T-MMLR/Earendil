#include <graphics/resources/ResourceManager.h>

using namespace Earendil::Graphics::Resources;

bool ResourceManager::HasAnyResourceOfType(Earendil::Guid ResourceTypeID) const
{
	auto it{ ResourcePools.find(ResourceTypeID) };
	if (it == ResourcePools.end())
	{
		return false;
	}
	return !it->second.get()->IsEmpty();
}

IResourcePool& ResourceManager::GetOrCreateResourcePool(Earendil::Guid ResourceTypeID)
{
	ASSERT(ResourceTypeRegistry);
	ASSERT(ResourceTypeRegistry.get()->IsResourceTypeRegistered(ResourceTypeID));

	const ResourceTypeInfo& info{ ResourceTypeRegistry.get()->GetResourceTypeInfo(ResourceTypeID) };
	ASSERT_N_EQUAL(info.CreateResourcePool, nullptr);

	auto it{ ResourcePools.find(ResourceTypeID) };
	if (it == ResourcePools.end())
	{
		return *ResourcePools.emplace(ResourceTypeID, info.CreateResourcePool()).first->second;
	}
	return *ResourcePools.at(ResourceTypeID).get();
}
