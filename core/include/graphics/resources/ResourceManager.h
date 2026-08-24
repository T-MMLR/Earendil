#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_MANAGER_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_MANAGER_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/Asserts.h> // ASSERT, ASSERT_DEBUG, ASSERT_N_EQUAL
#include <common/Result.h> // Result
#include <common/Handle.h> // Handle
#include <common/Guid.h> // Guid

#include <graphics/resources/ResourceCreationDesc.h> // BaseCreationDesc
#include <graphics/resources/private/ResourcePool.h> // IResourcePool, ResourcePool for ResourceTypeRegistry
#include <graphics/resources/ResourceTypeRegistry.h> // ResourceTypeRegistry

#include <memory> // std::unique_ptr
#include <unordered_map> // std::unordered_map
#include <string> // std::string

namespace Earendil::Graphics::Resources
{
	// Needs to be thread safe, ideally in the future, the renderer will create resources on a separate thread

	class ResourceManager
	{
	public:
		EARENDIL_API bool HasAnyResourceOfType(Earendil::Guid ResourceTypeID) const;
		EARENDIL_API Earendil::Result<Earendil::Handle, std::string> CreateResource(Earendil::Guid ResourceTypeID, const void* CreationDesc);
		// EARENDIL_API Earendil::Result<Earendil::Handle, std::string> CreateResource(const BaseCreationDesc& CreationDesc);


	private:
		IResourcePool& GetOrCreateResourcePool(Earendil::Guid ResourceTypeID);

		template<typename ResourceDescT>
		IResourcePool& GetOrCreateResourcePool()
		{
			return GetOrCreateResourcePool(ResourceDescT::ResourceTypeID);
		}
	private:
		std::unordered_map<Earendil::Guid, std::unique_ptr<IResourcePool>> ResourcePools;
		std::unique_ptr<ResourceTypeRegistry> ResourceTypeRegistry;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_MANAGER_H