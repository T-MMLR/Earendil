#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_MANAGER_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_MANAGER_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/Asserts.h> // ASSERT, ASSERT_DEBUG, ASSERT_N_EQUAL
#include <common/Handle.h> // Handle
#include <common/Guid.h> // Guid

#include <graphics/resources/ResourceTypeRegistry.h> // ResourceTypeRegistry

#include <vector> // std::vector
#include <memory> // std::unique_ptr
#include <optional> // std::optional, std::nullopt
#include <limits> // std::numeric_limits
#include <algorithm> // std::stable_partition
#include <unordered_map> // std::unordered_map

namespace Earendil::Graphics::Resources
{
	// Needs to be thread safe, ideally in the future, the renderer will create resources on a separate thread

	class ResourceManager
	{
	public:
		EARENDIL_API bool HasAnyResourceOfType(Earendil::Guid ResourceTypeID) const;

	private:
		IResourcePool& GetOrCreateResourcePool(Earendil::Guid ResourceTypeID);

		template<typename ResourceDescT>
		IResourcePool& GetOrCreateResourcePool()
		{
			return GetOrCreateResourcePool(ResourceDescT::ResourceTypeID)
		}
	private:
		std::unordered_map<Earendil::Guid, std::unique_ptr<IResourcePool>> ResourcePools;
		std::unique_ptr<ResourceTypeRegistry> ResourceTypeRegistry;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_MANAGER_H