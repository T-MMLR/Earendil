#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_TYPE_REGISTRY_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_TYPE_REGISTRY_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/Result.h> // EmptyResult
#include <common/Handle.h> // Handle
#include <common/Guid.h> // Guid

#include <string> // std::string
#include <unordered_map> // std::unordered_map
#include <cstdint> // std::uint8_t

namespace Earendil::Graphics::Resources
{
	using IsResourceSupportedFunction = bool(*)();
	using CreateResourceFunction = void*(*)(Guid ResourceTypeID, const void *CreateDesc);
	using DestroyResourceFunction = void(*)(Guid ResourceTypeID, const void *Resource);

	struct ResourceTypeCallbacks
	{
	public:
		IsResourceSupportedFunction IsResourceSupported;
		CreateResourceFunction CreateResource;
		DestroyResourceFunction DestroyResource;

	public:
		inline bool IsValid() const
		{
			return IsResourceSupported && CreateResource && DestroyResource;
		}
	};

	/**
	 * @brief This struct describes a graphics resource type. Since we are not using C++ RTTI or reflection (C++26 feature),
	 * this is a way to associate resource types Guid with functions, bypassing the need for virtual methods and vtables.
	 * 
	 * Any graphics API backend can register its resource type with functions for support query, creation and destruction of resources.
	 */
	struct ResourceTypeInfo
	{
#if defined(EARENDIL_DEBUG)
		// The display name is only kept in DEBUG builds, only the TypeUniqueID is needed all the time
		std::string TypeDisplayName;
#endif
		Guid TypeUniqueID;

		// Custom vtable functions, registered per graphics API
		ResourceTypeCallbacks Callbacks;
	};

	/**
	 * @brief An enum describing current graphics API support for a graphics resource type.
	 */
	enum class ResourceTypeSupport : std::uint8_t
	{
		/**
		 * @brief The type is unknown and not register, no information on support.
		 * @see ResourceTypeRegistry::IsResourceTypeRegistered
		 */
		NOT_REGISTERED,
		/**
		 * @brief The resource type is unsupported by the underlying graphics API.
		 */
		NOT_SUPPORTED,
		/**
		 * @brief The resource type is supported by the underlying graphics API, creation should be possible.
		 */
		SUPPORTED
	};

	/**
	 * @brief Only one instance should exist per IGraphicsService.
	 */
	class ResourceTypeRegistry
	{
	public:
		[[nodiscard]] EARENDIL_API Earendil::EmptyResult<std::string> RegisterResourceType(const char *TypeDisplayName);
		[[nodiscard]] EARENDIL_API Earendil::EmptyResult<std::string> RegisterResourceType(Guid TypeUniqueID);
		// This can be used to check if a resource type is supported
		EARENDIL_API bool IsResourceTypeRegistered(const Guid& TypeUniqueID) const;
		EARENDIL_API const ResourceTypeInfo& GetResourceTypeInfo(const Guid& TypeUniqueID) const;
		EARENDIL_API ResourceTypeSupport IsResourceTypeSupported(const Guid& TypeUniqueID) const;

	private:
		[[nodiscard]] Earendil::EmptyResult<std::string> RegisterResourceTypeInternal(ResourceTypeInfo Info);

	private:
		// Guid can be used as a key for std::unordered map as it provides operator == (through the spaceship operator) and a specialized std::hash implementation
		std::unordered_map<Guid, ResourceTypeInfo> ResourceTypes{};
	};
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_TYPE_REGISTRY_H