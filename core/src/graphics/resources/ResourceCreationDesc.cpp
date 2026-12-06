#include <graphics/resources/ResourceCreationDesc.h>

using namespace Earendil::Graphics::Resources;

BaseCreationDesc::BaseCreationDesc([[maybe_unused]] std::string ResourceDebugName) noexcept
#if defined(EARENDIL_DEBUG)
	: ResourceDebugName{ ResourceDebugName }
#else
#endif
{
}

const std::string& BaseCreationDesc::GetResourceName() const
{
#if defined(EARENDIL_DEBUG)
	return ResourceDebugName;
#else
	static std::string NAME{ "Resource" };
	return NAME;
#endif
}

const std::underlying_type_t<ResourceFlags> BaseCreationDesc::GetResourceFlags() const
{
	return Flags;
}

const ResourceMemoryVisibility BaseCreationDesc::GetResourceMemoryVisibility() const
{
	return MemoryVisibilityHint;
}
