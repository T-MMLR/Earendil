#include <graphics/resources/ResourceTypeRegistry.h>

#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT

#include <string_view> // std::string_view
#include <format> // std::format
#include <utility> // std::move

using namespace Earendil::Graphics::Resources;
using namespace Earendil;

EmptyResult<std::string> ResourceTypeRegistry::UnregisterResourceType(const Guid& TypeUniqueID)
{
	if (!IsResourceTypeRegistered(TypeUniqueID))
	{
		return Error<std::string>(std::format("Resource type GUID {} isn't registered.", TypeUniqueID.ToString()));
	}

	if (ResourceTypes.erase(TypeUniqueID) == 0)
	{
		return Error<std::string>(std::format("Could not erase resource type with GUID {}.", TypeUniqueID.ToString()));
	}
	return {};
}

bool ResourceTypeRegistry::IsResourceTypeRegistered(const Guid& TypeUniqueID) const
{
	return ResourceTypes.contains(TypeUniqueID);
}

const ResourceTypeInfo& ResourceTypeRegistry::GetResourceTypeInfo(const Guid& TypeUniqueID) const
{
	ASSERT(IsResourceTypeRegistered(TypeUniqueID));
	return ResourceTypes.at(TypeUniqueID);
}

ResourceTypeSupport ResourceTypeRegistry::GetResourceTypeSupport(const Guid& TypeUniqueID) const
{
	auto it{ ResourceTypes.find(TypeUniqueID) };
	if (it == ResourceTypes.end())
	{
		return ResourceTypeSupport::NOT_REGISTERED;
	}
	const ResourceTypeInfo& type_info{ it->second };

	ASSERT(type_info.Callbacks.IsValid());
	
	return type_info.Callbacks.IsResourceSupported() ? ResourceTypeSupport::SUPPORTED : ResourceTypeSupport::NOT_SUPPORTED;
}

auto ResourceTypeRegistry::cbegin() const noexcept
{
	return ResourceTypes.cbegin();
}

auto ResourceTypeRegistry::cend() const noexcept
{
	return ResourceTypes.cend();
}

EmptyResult<std::string> ResourceTypeRegistry::RegisterResourceTypeInternal(ResourceTypeInfo Info)
{
	ASSERT_DEBUG(!Info.TypeDisplayName.empty());

	if (IsResourceTypeRegistered(Info.TypeUniqueID))
	{
#if defined(EARENDIL_DEBUG)
		return Error<std::string>(std::format("Resource type '{}' (GUID : {}) is already registered.", Info.TypeDisplayName, Info.TypeUniqueID.ToString()));
#else
		return Error<std::string>(std::format("Resource type (GUID : {}) is already registered.", Info.TypeUniqueID.ToString()));
#endif
	}

	ResourceTypes.emplace(Info.TypeUniqueID, std::move(Info));
	return {};
}
