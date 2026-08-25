#include "D3D12Resources.h"

#include <graphics/resources/ResourceTypeRegistry.h> // ResourceTypeRegistry
#include <graphics/resources/ResourceManager.h> // ResourceTypeRegistry
#include "../D3D12GraphicsLogicalDevice.h"
#include "../D3D12GAL.h" // D3D12GAL_LOGGER

#include <common/Logger.h> // LOG_ERROR_BREAK, LOG_INFO
#include <graphics/resources/types/Buffer.h> // BufferCreationDesc

#include <utility> // std::move


using namespace Earendil::D3D12GAL::Resources;
using namespace Earendil::Graphics::Resources;


D3D12Resources::D3D12Resources(D3D12GraphicsLogicalDevice& Owner) : Owner{ Owner }, RegisteredTypes{}
{
}

D3D12Resources::~D3D12Resources() noexcept
{
	UnregisterD3D12Resources();
}

void D3D12Resources::RegisterD3D12Resources()
{
	UnregisterD3D12Resources();

	ResourceManager& manager{ Owner.GetResourceManager() };
	ResourceTypeRegistry& registry{ manager.GetResourceTypeRegistry() };
	
	auto register_type{
		[this, &registry]<ResourceCreationDesc ResourceDescT>(ResourceTypeCallbacks Callbacks, const char *Name) -> void
		{
			 EmptyResult<std::string> result{  registry.RegisterResourceType<ResourceDescT>(std::move(Callbacks), Name) };
			 if (result.IsError())
			 {
				 LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not register type {} : '{}'", Name, result.ErrorValue());
			 }
			 else
			 {
				 this->RegisteredTypes.push_back(ResourceDescT::ResourceTypeID);
				 LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "Registered resource type '{}' with GUID '{}'.", Name, ResourceDescT::ResourceTypeID.ToString());
			 }
		}
	};

#define REGISTER_RESOURCE_TYPE(T, Name) register_type.template operator()<T>(ResourceTypeCallbacks{}, (Name));

	REGISTER_RESOURCE_TYPE(BufferCreationDesc, "D3D12 Buffer")

#undef REGISTER_RESOURCE_TYPE

}

void D3D12Resources::UnregisterD3D12Resources()
{
	ResourceManager& manager{ Owner.GetResourceManager() };
	ResourceTypeRegistry& registry{ manager.GetResourceTypeRegistry() };

	for (const Guid& resource_type : RegisteredTypes)
	{
		std::ignore = registry.UnregisterResourceType(resource_type);
	}

	RegisteredTypes.clear();
}
