#include <graphics/resources/ResourceManager.h>

#include <format> // std::format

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

Earendil::Result<Earendil::Handle, std::string> ResourceManager::CreateResource(Earendil::Guid ResourceTypeID, const void* CreationDesc)
{
	ASSERT(ResourceTypeRegistry);

	IResourcePool& pool{ GetOrCreateResourcePool(ResourceTypeID) };
	Earendil::Handle handle{ pool.CreateResource(CreationDesc, true) };
	

	return Earendil::Valid<Earendil::Handle>(handle);
}

/*Earendil::Result<Earendil::Handle, std::string> ResourceManager::CreateResource(const BaseCreationDesc& CreationDesc)
{
	return CreateResource(CreationDesc, &CreationDesc);
}*/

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
