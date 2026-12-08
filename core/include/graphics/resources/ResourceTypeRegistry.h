#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_TYPE_REGISTRY_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_TYPE_REGISTRY_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/Result.h> // EmptyResult
#include <common/Handle.h> // Handle
#include <common/Guid.h> // Guid
#include <graphics/resources/ResourceCreationDesc.h> // ResourceDescConcept

#include <string> // std::string
#include <string_view> // std::string_view
#include <unordered_map> // std::unordered_map
#include <cstdint> // std::uint8_t
#include <memory> // std::unique_ptr

namespace Earendil::Graphics
{
	class IGraphicsLogicalDevice;
}

namespace Earendil::Graphics::Resources
{
	class IResourcePool;
	template<ResourceDescConcept ResourceDescT>
	class ResourcePool;

	// Callback and creation functions
	using IsResourceSupportedFunction = bool(*)();
	using ValidateCreateDescFunction = EmptyResult<std::string>(*)(IGraphicsLogicalDevice& Device, Guid ResourceTypeID, const void *CreateDesc);
	using CreateResourceFunction = void*(*)(IGraphicsLogicalDevice& Device, Guid ResourceTypeID, const void *CreateDesc);
	using DestroyResourceFunction = void(*)(IGraphicsLogicalDevice& Device, Guid ResourceTypeID, void *Resource);
	using CreateResourcePoolFunction = std::unique_ptr<IResourcePool>(*)(IGraphicsLogicalDevice& Owner);

	/**
	 * @brief This class holds the common callbacks for resource management,
	 * and should be provided by the underlying graphics API.
	 */
	struct ResourceTypeCallbacks
	{
	public:
		// In C++26, use std::function_ref, to allow capturing lambdas
		IsResourceSupportedFunction IsResourceSupported;
		ValidateCreateDescFunction ValidateCreateDesc;
		CreateResourceFunction CreateResource;
		DestroyResourceFunction DestroyResource;

	public:
		constexpr bool IsValid() const
		{
			return IsResourceSupported && ValidateCreateDesc && CreateResource && DestroyResource;
		}
	};

	/**
	 * @brief This struct describes a graphics resource type at runtime. Since we are not using C++ RTTI or reflection (C++26 feature),
	 * this is a way to associate resource types Guid with functions, bypassing the need for virtual methods and vtables.
	 * 
	 * Any graphics API backend can register its resource type with functions for support query, creation and destruction of resources.
	 */
	struct ResourceTypeInfo
	{
	public:
#if defined(EARENDIL_DEBUG)
		// The display name is only kept in DEBUG builds, only the TypeUniqueID is needed all the time
		std::string TypeDisplayName;
#endif
		Guid TypeUniqueID;
		ResourceKind Kind;

		// Custom vtable functions, registered per graphics API
		ResourceTypeCallbacks Callbacks;

		// Generated automatically by ResourceTypeRegistry
		CreateResourcePoolFunction CreateResourcePool;
		// Same as ResourceTypeCallbacks::ValidateCreateDesc but provided by the core library for generic checks. Checked first (if non nullptr) and then ResourceTypeCallbacks::ValidateCreateDesc
		ValidateCreateDescFunction CommonValidateCreateDesc{ nullptr };

	public:
		inline std::string GetDisplayName() const
		{
#if defined(EARENDIL_DEBUG)
			return TypeDisplayName;
#else
			return TypeUniqueID.ToString();
#endif
		}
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
		template<ResourceDescConcept ResourceDescT>
		[[nodiscard]] Earendil::EmptyResult<std::string> RegisterResourceType(ResourceTypeCallbacks APICallbacks, const char *TypeDisplayName = nullptr)
		{
			const bool is_name_empty{ TypeDisplayName == nullptr || std::string_view(TypeDisplayName).empty() };

			ValidateCreateDescFunction pointer_common_validate{ nullptr };
			if constexpr (requires { static_cast<ValidateCreateDescFunction>(&ResourceDescT::Validate); })
			{
				pointer_common_validate = static_cast<ValidateCreateDescFunction>(&ResourceDescT::Validate);
			}

			ResourceTypeInfo info
			{
#if defined(EARENDIL_DEBUG)
				.TypeDisplayName = is_name_empty ? std::format("RESOURCE TYPE {}", ResourceDescT::ResourceTypeID.ToString()) : TypeDisplayName,
#endif
				.TypeUniqueID = ResourceDescT::ResourceTypeID,
				.Kind = ResourceDescT::Kind,
				.Callbacks = APICallbacks,
				.CreateResourcePool = [](IGraphicsLogicalDevice& Owner) -> std::unique_ptr<IResourcePool> { return std::make_unique<ResourcePool<ResourceDescT>>(Owner); },
				.CommonValidateCreateDesc = pointer_common_validate
			};

			return RegisterResourceTypeInternal(std::move(info));
		}
		[[nodiscard]] EARENDIL_API Earendil::EmptyResult<std::string> UnregisterResourceType(const Guid& TypeUniqueID);
		// This can be used to check if a resource type is supported
		[[nodiscard]] EARENDIL_API bool IsResourceTypeRegistered(const Guid& TypeUniqueID) const;
		[[nodiscard]] EARENDIL_API const ResourceTypeInfo& GetResourceTypeInfo(const Guid& TypeUniqueID) const;
		/**
		 * @brief Queries whether a specific resource type is supported on the graphics API. A specific value (ResourceTypeSupport::NOT_REGISTERED)
		 * is returned is the resource type ID is not registered yet or unknown.
		 * @param TypeUniqueID The resource type unique ID.
		 * @return An enum value indicating whether the resource type is supported or not (or even if it is not registered yet).
		 */
		[[nodiscard]] EARENDIL_API ResourceTypeSupport GetResourceTypeSupport(const Guid& TypeUniqueID) const;

		auto cbegin() const noexcept;
		auto cend() const noexcept;

	private:
		[[nodiscard]] EARENDIL_API Earendil::EmptyResult<std::string> RegisterResourceTypeInternal(ResourceTypeInfo Info);

	private:
		// Guid can be used as a key for std::unordered map as it provides operator == (through the spaceship operator) and a specialized std::hash implementation
		std::unordered_map<Guid, ResourceTypeInfo> ResourceTypes{};
	};
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_RESOURCE_TYPE_REGISTRY_H