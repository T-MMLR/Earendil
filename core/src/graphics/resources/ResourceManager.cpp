#include <graphics/resources/ResourceManager.h>

#include <common/Asserts.h> // ASSERT, ASSERT_DEBUG

#include <graphics/IGraphicsLogicalDevice.h> // IGraphicsLogicalDevice for ResourcePool
#include <graphics/resources/private/ResourcePool.h> // IResourcePool, ResourcePool for ResourceTypeRegistry
#include <graphics/resources/ResourceTypeRegistry.h> // ResourceTypeRegistry

#include <format> // std::format
#include <tuple> // std::ignore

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

Earendil::EmptyResult<std::string> ResourceManager::ReleaseResource(Earendil::Guid ResourceTypeID, Earendil::Handle ResourceHandle, ExternalAllocationRelease ExternalResourceReleasePolicy /*= ExternalAllocationRelease::NO_RELEASE_EXTERNAL_RESOURCE*/)
{
	using namespace std::string_literals;
	ASSERT_N_EQUAL(TypeRegistry, nullptr);

	if (!TypeRegistry.get()->IsResourceTypeRegistered(ResourceTypeID))
	{
		return Earendil::Error<std::string>(std::format("Resource type {} not registered.", ResourceTypeID.ToString()));
	}

	if (TypeRegistry.get()->GetResourceTypeSupport(ResourceTypeID) != ResourceTypeSupport::SUPPORTED)
	{
		return Earendil::Error<std::string>(std::format("Resource type {} not supported.", ResourceTypeID.ToString()));
	}

	if (!ResourceHandle.IsValid())
	{
		return Earendil::Error<std::string>("Invalid resource handle."s);
	}

	const ResourceTypeInfo& info{ TypeRegistry.get()->GetResourceTypeInfo(ResourceTypeID) };
	ASSERT_N_EQUAL(info.CreateResourcePool, nullptr);

	auto it{ ResourcePools.find(ResourceTypeID) };
	if (it == ResourcePools.end())
	{
		return Earendil::Error<std::string>("Resource pool not found for resource type."s);
	}

	auto resource_pool{ ResourcePools.at(ResourceTypeID).get() };
	ASSERT_N_EQUAL(resource_pool, nullptr);

	if (!resource_pool->HasResource(ResourceHandle))
	{
		return Earendil::Error<std::string>("Resource not found."s);
	}

	const bool release_external{ ExternalResourceReleasePolicy == ExternalAllocationRelease::RELEASE_EXTERNAL };
	if (release_external && !resource_pool->IsExternal(ResourceHandle))
	{
		return Earendil::Error<std::string>("Resource is not external but 'ExternalResourceReleasePolicy' is RELEASE_EXTERNAL."s);
	}

	resource_pool->ReleaseResource(ResourceHandle, release_external);
	return {};
}

void ResourceManager::ReleaseAllResources()
{
	for (auto& [resource_type_id, resource_pool] : ResourcePools)
	{
		ASSERT_N_EQUAL(resource_pool, nullptr);
		std::ignore = resource_pool->ReleaseAllResources();
	}
	ResourceTypes.clear();
	ResourcePools.clear();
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
