#include <graphics/resources/ResourceManager.h>

#include <common/Asserts.h> // ASSERT, ASSERT_DEBUG

#include <graphics/IGraphicsLogicalDevice.h> // IGraphicsLogicalDevice for ResourcePool
#include <graphics/resources/private/ResourcePool.h> // IResourcePool, ResourcePool for ResourceTypeRegistry
#include <graphics/resources/ResourceTypeRegistry.h> // ResourceTypeRegistry

#include <format> // std::format
#include <tuple> // std::ignore

using namespace Earendil::Graphics::Resources;

ResourceManager::ResourceManager(IGraphicsLogicalDevice& Owner) noexcept : Owner{ Owner }, ResourcePools{}, TypeRegistry { std::make_unique<ResourceTypeRegistry>() }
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

	// First check the common validation function (if available) provided by the library
	if (info.CommonValidateCreateDesc)
	{
		Earendil::EmptyResult<std::string> common_result{ info.CommonValidateCreateDesc(Owner, ResourceTypeID, CreationDesc) };
		if (common_result.IsError())
		{
			return Earendil::Error<std::string>(common_result.ErrorValue());
		}
	}

	// Then check the per-graphics API validation callback
	ASSERT_N_EQUAL(info.Callbacks.ValidateCreateDesc, nullptr);

	Earendil::EmptyResult<std::string> result{ info.Callbacks.ValidateCreateDesc(Owner, ResourceTypeID, CreationDesc) };
	if (result.IsError())
	{
		return Earendil::Error<std::string>(result.ErrorValue());
	}
	return Earendil::EmptyResult<std::string>();
}

Earendil::Result<Earendil::Graphics::Resources::ResourceHandle, std::string> ResourceManager::CreateResource(Earendil::Guid ResourceTypeID, const void* CreationDesc)
{
	ASSERT_N_EQUAL(TypeRegistry, nullptr);
	ASSERT_N_EQUAL(CreationDesc, nullptr);

	if (Earendil::EmptyResult<std::string> result{ ValidateCreationDesc(ResourceTypeID, CreationDesc) }; result.IsError())
	{
		return Earendil::Error<std::string>(result.ErrorValue());
	}

	IResourcePool& pool{ GetOrCreateResourcePool(ResourceTypeID) };
	Earendil::Graphics::Resources::ResourceHandle handle{ .Resource = pool.CreateResource(CreationDesc, true), .ResourceTypeID = ResourceTypeID };

	return Earendil::Valid<Earendil::Graphics::Resources::ResourceHandle>(handle);
}

Earendil::Result<Earendil::Graphics::Resources::ResourceHandle, std::string> ResourceManager::AddExternalResource(Earendil::Guid ResourceTypeID, const void *CreationDesc, void *NativeResource)
{
	ASSERT_N_EQUAL(TypeRegistry, nullptr);
	ASSERT_N_EQUAL(CreationDesc, nullptr);
	ASSERT_N_EQUAL(NativeResource, nullptr);

	if (Earendil::EmptyResult<std::string> result{ ValidateCreationDesc(ResourceTypeID, CreationDesc) }; result.IsError())
	{
		return Earendil::Error<std::string>(result.ErrorValue());
	}

	IResourcePool& pool{ GetOrCreateResourcePool(ResourceTypeID) };
	Earendil::Graphics::Resources::ResourceHandle handle{ .Resource = pool.AddExternalResource(CreationDesc, NativeResource), .ResourceTypeID = ResourceTypeID };
	return Earendil::Valid<Earendil::Graphics::Resources::ResourceHandle>(handle);
}

Earendil::EmptyResult<std::string> ResourceManager::ReleaseResource(const Earendil::Graphics::Resources::ResourceHandle& Handle, ExternalAllocationRelease ExternalResourceReleasePolicy /*= ExternalAllocationRelease::NO_RELEASE_EXTERNAL_RESOURCE*/)
{
	using namespace std::string_literals;
	ASSERT_N_EQUAL(TypeRegistry, nullptr);

	if (!TypeRegistry.get()->IsResourceTypeRegistered(Handle.ResourceTypeID))
	{
		return Earendil::Error<std::string>(std::format("Resource type {} not registered.", Handle.ResourceTypeID.ToString()));
	}

	if (TypeRegistry.get()->GetResourceTypeSupport(Handle.ResourceTypeID) != ResourceTypeSupport::SUPPORTED)
	{
		return Earendil::Error<std::string>(std::format("Resource type {} not supported.", Handle.ResourceTypeID.ToString()));
	}

	if (!Handle.IsValid())
	{
		return Earendil::Error<std::string>("Invalid resource handle."s);
	}

	const ResourceTypeInfo& info{ TypeRegistry.get()->GetResourceTypeInfo(Handle.ResourceTypeID) };
	ASSERT_N_EQUAL(info.CreateResourcePool, nullptr);

	auto it{ ResourcePools.find(Handle.ResourceTypeID) };
	if (it == ResourcePools.end())
	{
		return Earendil::Error<std::string>("Resource pool not found for resource type."s);
	}

	auto resource_pool{ ResourcePools.at(Handle.ResourceTypeID).get() };
	ASSERT_N_EQUAL(resource_pool, nullptr);

	if (!resource_pool->HasResource(Handle.Resource))
	{
		return Earendil::Error<std::string>("Resource not found."s);
	}

	const bool release_external{ ExternalResourceReleasePolicy == ExternalAllocationRelease::RELEASE_EXTERNAL };
	if (release_external && !resource_pool->IsExternal(Handle.Resource))
	{
		return Earendil::Error<std::string>("Resource is not external but 'ExternalResourceReleasePolicy' is RELEASE_EXTERNAL."s);
	}

	resource_pool->ReleaseResource(Handle.Resource, release_external);
	return {};
}

void ResourceManager::ReleaseAllResources()
{
	for (auto& [resource_type_id, resource_pool] : ResourcePools)
	{
		ASSERT_N_EQUAL(resource_pool, nullptr);
		std::ignore = resource_pool->ReleaseAllResources();
	}
	ResourcePools.clear();
}

bool ResourceManager::HasResource(Earendil::Graphics::Resources::ResourceHandle Handle) const
{
	if (!Handle.IsValid())
	{
		return false;
	}

	auto it{ ResourcePools.find(Handle.ResourceTypeID) };
	// No resource of that type
	if (it == ResourcePools.cend())
	{
		return false;
	}

	return it->second.get()->HasResource(Handle.Resource);
}

bool ResourceManager::IsResourceOfType(Earendil::Graphics::Resources::ResourceHandle Handle, Earendil::Graphics::Resources::ResourceKind Kind) const
{
	// Slow !!
	ASSERT_DEBUG(HasResource(Handle));

	if (GetResourceTypeRegistry().IsResourceTypeRegistered(Handle.ResourceTypeID))
	{
		const ResourceTypeInfo& info{ GetResourceTypeRegistry().GetResourceTypeInfo(Handle.ResourceTypeID) };
		return info.Kind == Kind;
	}
	return false;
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
