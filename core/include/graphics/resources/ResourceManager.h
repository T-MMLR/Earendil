#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_MANAGER_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_MANAGER_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/Asserts.h> // ASSERT, ASSERT_DEBUG, ASSERT_N_EQUAL
#include <common/Result.h> // Result
#include <common/Handle.h> // Handle
#include <common/Guid.h> // Guid

#include <graphics/resources/ResourceCreationDesc.h> // ResourceDescConcept, BaseCreationDesc, TypedResourceHandle
#include <graphics/resources/private/IResourcePool.h> // IResourcePool, ResourcePool for ResourceTypeRegistry


#include <memory> // std::unique_ptr
#include <unordered_map> // std::unordered_map
#include <string> // std::string
#include <utility> // std::reference_wrapper, std::move
#include <optional> // std::optional

namespace Earendil::Graphics
{
	class IGraphicsLogicalDevice;
}

namespace Earendil::Graphics::Resources
{
	class ResourceTypeRegistry;

	// Needs to be thread safe, ideally in the future, the renderer will create resources on a separate thread

	enum class ExternalAllocationRelease
	{
		NO_RELEASE_EXTERNAL_RESOURCE,
		RELEASE_EXTERNAL,
	};

	class ResourceManager
	{
	public:
		EARENDIL_API ResourceManager(IGraphicsLogicalDevice& Owner) noexcept;
		// We need an explicit destructor (defined in .cpp) so that the unique_ptr can compile with forward declared ResourceTypeRegistry.
		// Otherwise, the default implicit constructor is generated inline ("in the .h") and therefore doesn't have access to ResourceTypeRegistry's definition for the default destructor to compile
		EARENDIL_API ~ResourceManager() noexcept;

		EARENDIL_API bool HasAnyResourceOfType(Earendil::Guid ResourceTypeID) const;
		[[nodiscard]] EARENDIL_API Earendil::EmptyResult<std::string> ValidateCreationDesc(Earendil::Guid ResourceTypeID, const void *CreationDesc);
		[[nodiscard]] EARENDIL_API Earendil::Result<Earendil::Handle, std::string> CreateResource(Earendil::Guid ResourceTypeID, const void* CreationDesc);
		[[nodiscard]] EARENDIL_API Earendil::Result<Earendil::Handle, std::string> AddExternalResource(Earendil::Guid ResourceTypeID, const void *CreationDesc, void *NativeResource);
		[[nodiscard]] EARENDIL_API Earendil::EmptyResult<std::string> ReleaseResource(Earendil::Guid ResourceTypeID, Earendil::Handle ResourceHandle, ExternalAllocationRelease ExternalResourceReleasePolicy = ExternalAllocationRelease::NO_RELEASE_EXTERNAL_RESOURCE);
		/**
		 * Releases all resources, even external resources (equivalent of ExternalAllocationRelease::RELEASE_EXTERNAL)
		 */
		EARENDIL_API void ReleaseAllResources();
		EARENDIL_API bool HasResource(Earendil::Handle ResourceHandle, Earendil::Guid ResourceTypeID) const;
		[[nodiscard]] EARENDIL_API ResourceTypeRegistry& GetResourceTypeRegistry() const;

		/**
		 * @brief Prefer this version for clarity, which infers the resource type ID from the argument.
		 * @tparam ResourceDescT A BaseCreationDesc derived class.
		 * @param CreationDesc A resource creation description.
		 * @return A Handle to the resource or an error message if failed.
		 */
		template<ResourceDescConcept ResourceDescT>
		[[nodiscard]] Earendil::Result<TypedResourceHandle<ResourceDescT>, std::string> CreateResource(const ResourceDescT& CreationDesc)
		{
			return CreateResource(ResourceDescT::ResourceTypeID, &CreationDesc);
		}

		template<ResourceDescConcept ResourceDescT>
		[[nodiscard]] Earendil::Result<TypedResourceHandle<ResourceDescT>, std::string> AddExternalResource(const ResourceDescT& CreationDesc, void *NativeResource)
		{
			return AddExternalResource(ResourceDescT::ResourceTypeID, &CreationDesc, NativeResource);
		}

		template<ResourceDescConcept ResourceDescT>
		[[nodiscard]] bool HasResource(const TypedResourceHandle<ResourceDescT>& ResourceHandle) const
		{
			return HasResource(ResourceHandle, ResourceDescT::ResourceTypeID);
		}

	private:
		IResourcePool& GetOrCreateResourcePool(Earendil::Guid ResourceTypeID);

		template<ResourceDescConcept ResourceDescT>
		IResourcePool& GetOrCreateResourcePool()
		{
			return GetOrCreateResourcePool(ResourceDescT::ResourceTypeID);
		}
	private:
		std::reference_wrapper<IGraphicsLogicalDevice> Owner;
		std::unordered_map<Earendil::Guid, std::unique_ptr<IResourcePool>> ResourcePools;
		std::unordered_map<Earendil::Handle, Earendil::Guid> ResourceTypes;
		std::unique_ptr<ResourceTypeRegistry> TypeRegistry;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_MANAGER_H