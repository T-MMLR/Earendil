#include <graphics/resources/ResourceTypeRegistry.h>

#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT

#include <string_view> // std::string_view
#include <format> // std::format
#include <utility> // std::move

using namespace Earendil::Graphics::Resources;
using namespace Earendil;

EmptyResult<std::string> ResourceTypeRegistry::RegisterResourceType(const char *TypeDisplayName)
{
	ASSERT_N_EQUAL(TypeDisplayName, nullptr);
	ASSERT(!std::string_view(TypeDisplayName).empty());

	ResourceTypeInfo info
	{
		.TypeDisplayName = TypeDisplayName,
		.TypeUniqueID = Guid(TypeDisplayName)
	};

	return RegisterResourceTypeInternal(std::move(info));
}

EmptyResult<std::string> ResourceTypeRegistry::RegisterResourceType(Guid TypeUniqueID)
{
	ResourceTypeInfo info
	{
		.TypeDisplayName = std::format("RESOURCE {}", TypeUniqueID.ToString()),
		.TypeUniqueID = TypeUniqueID
	};

	return RegisterResourceTypeInternal(std::move(info));
}

bool ResourceTypeRegistry::IsResourceTypeRegistered(const Guid& TypeUniqueID) const
{
	return ResourceTypes.contains(TypeUniqueID);
}

EmptyResult<std::string> ResourceTypeRegistry::RegisterResourceTypeInternal(ResourceTypeInfo Info)
{
	ASSERT(!Info.TypeDisplayName.empty());

	if (IsResourceTypeRegistered(Info.TypeUniqueID))
	{
		return Error<std::string>(std::format("Resource type '{}' (GUID : {}) is already registered.", Info.TypeDisplayName, Info.TypeUniqueID.ToString()));
	}

	ResourceTypes.emplace(Info.TypeUniqueID, std::move(Info));
	return {};
}
