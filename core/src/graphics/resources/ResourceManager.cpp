#include <graphics/resources/ResourceManager.h>

#include <common/Asserts.h> // ASSERT, ASSERT_DEBUG
#include <graphics/resources/private/ResourcePool.h> // IResourcePool, ResourcePool for ResourceTypeRegistry
#include <graphics/resources/ResourceTypeRegistry.h> // ResourceTypeRegistry

#include <format> // std::format

using namespace Earendil::Graphics::Resources;

ResourceManager::ResourceManager(IGraphicsLogicalDevice& Owner) noexcept : Owner{ Owner }, ResourcePools{}, ResourceTypes{}, TypeRegistry { std::make_unique<ResourceTypeRegistry>() }
{
}

ResourceManager::~ResourceManager() noexcept
{
}

bool ResourceManager::HasAnyResourceOfType(Earendil::Guid ResourceTypeID) const
{
	auto it{ ResourcePools.find(ResourceTypeID) };
	if (it == ResourcePools.end())
	{
		return false;
	}
	return !it->second.get()->IsEmpty();
}

Earendil::EmptyResult<std::string> ResourceManager::ValidateCreationDesc(Earendil::Guid ResourceTypeID, const void *CreationDesc)
{
	ASSERT_N_EQUAL(TypeRegistry, nullptr);
	ASSERT_N_EQUAL(CreationDesc, nullptr);
	ASSERT(TypeRegistry.get()->IsResourceTypeRegistered(ResourceTypeID));

	const ResourceTypeInfo& info{ TypeRegistry.get()->GetResourceTypeInfo(ResourceTypeID) };
	ASSERT_N_EQUAL(info.Callbacks.ValidateCreateDesc, nullptr);

	Earendil::EmptyResult<std::string> result{ info.Callbacks.ValidateCreateDesc(Owner, ResourceTypeID, CreationDesc) };
	if (result.IsError())
	{
		return Earendil::Error<std::string>(result.ErrorValue());
	}
	return Earendil::EmptyResult<std::string>();
}

Earendil::Result<Earendil::Handle, std::string> ResourceManager::CreateResource(Earendil::Guid ResourceTypeID, const void* CreationDesc)
{
	ASSERT_N_EQUAL(TypeRegistry, nullptr);
	ASSERT_N_EQUAL(CreationDesc, nullptr);

	if (Earendil::EmptyResult<std::string> result{ ValidateCreationDesc(ResourceTypeID, CreationDesc) }; result.IsError())
	{
		return Earendil::Error<std::string>(result.ErrorValue());
	}

	IResourcePool& pool{ GetOrCreateResourcePool(ResourceTypeID) };
	Earendil::Handle handle{ pool.CreateResource(CreationDesc, true) };
	
	ASSERT_DEBUG(!ResourceTypes.contains(handle));
	ResourceTypes.emplace(handle, ResourceTypeID);

	return Earendil::Valid<Earendil::Handle>(handle);
}

/*Earendil::Result<Earendil::Handle, std::string> ResourceManager::CreateResource(const BaseCreationDesc& CreationDesc)
{
	return CreateResource(CreationDesc, &CreationDesc);
}*/

Earendil::Result<Earendil::Handle, std::string> ResourceManager::AddExternalResource(Earendil::Guid ResourceTypeID, const void *CreationDesc, void *NativeResource)
{
	ASSERT_N_EQUAL(TypeRegistry, nullptr);
	ASSERT_N_EQUAL(CreationDesc, nullptr);
	ASSERT_N_EQUAL(NativeResource, nullptr);

	if (Earendil::EmptyResult<std::string> result{ ValidateCreationDesc(ResourceTypeID, CreationDesc) }; result.IsError())
	{
		return Earendil::Error<std::string>(result.ErrorValue());
	}

	IResourcePool& pool{ GetOrCreateResourcePool(ResourceTypeID) };
	Earendil::Handle handle{ pool.AddExternalResource(CreationDesc, NativeResource) };
	return Earendil::Valid<Earendil::Handle>(handle);
}

std::optional<Earendil::Guid> ResourceManager::GetResourceType(Earendil::Handle ResourceHandle) const
{
	if (!ResourceHandle.IsValid())
	{
		return std::nullopt;
	}

	for (auto& kvp : ResourcePools)
	{
		if (kvp.second.get()->HasResource(ResourceHandle))
		{
			return kvp.first;
		}
	}

	return std::nullopt;
}

bool ResourceManager::HasResource(Earendil::Handle ResourceHandle, Earendil::Guid ResourceTypeID) const
{
	if (!ResourceHandle.IsValid())
	{
		return false;
	}

	auto it{ ResourcePools.find(ResourceTypeID) };
	// No resource of that type
	if (it == ResourcePools.cend())
	{
		return false;
	}

	return it->second.get()->HasResource(ResourceHandle);
}

bool ResourceManager::HasResource(Earendil::Handle ResourceHandle) const
{
	return GetResourceType(ResourceHandle).has_value();
}

ResourceTypeRegistry& ResourceManager::GetResourceTypeRegistry() const
{
	return *TypeRegistry.get();
}

IResourcePool& ResourceManager::GetOrCreateResourcePool(Earendil::Guid ResourceTypeID)
{
	ASSERT_N_EQUAL(TypeRegistry, nullptr);
	ASSERT(TypeRegistry.get()->IsResourceTypeRegistered(ResourceTypeID));

	const ResourceTypeInfo& info{ TypeRegistry.get()->GetResourceTypeInfo(ResourceTypeID) };
	ASSERT_N_EQUAL(info.CreateResourcePool, nullptr);

	auto it{ ResourcePools.find(ResourceTypeID) };
	if (it == ResourcePools.end())
	{
		return *ResourcePools.emplace(ResourceTypeID, info.CreateResourcePool(Owner)).first->second;
	}
	return *ResourcePools.at(ResourceTypeID).get();
}
