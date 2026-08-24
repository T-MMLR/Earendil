#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_CREATION_DESC_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_CREATION_DESC_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/Guid.h> // Guid

#include <string> // std::string
#include <concepts> // std::same_as, std::derived_from
#include <type_traits> // std::is_polymorphic_v, std::remove_cvref_t

namespace Earendil::Graphics::Resources
{
	class BaseCreationDesc
	{
	public:
#if defined(EARENDIL_DEBUG)
		std::string ResourceDebugName;
#endif
		// Resource flags

	};

	/**
	 * Concept that specifies what is a resource creation description type :
	 * - A static variable named "ResourceTypeID", of type Guid
	 */
	template<typename T>
	concept ResourceCreationDesc = requires
	{
		requires std::same_as<std::remove_cvref_t<decltype(T::ResourceTypeID)>, Earendil::Guid>;
		requires std::derived_from<T, BaseCreationDesc>;
		// Allow inheritance but no vtable/vptr, to avoid using too much memory in the ResourcePool
		requires !std::is_polymorphic_v<T>;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_CREATION_DESC_H