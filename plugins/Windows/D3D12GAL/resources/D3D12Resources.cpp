#include "D3D12Resources.h"

#include <graphics/resources/ResourceTypeRegistry.h> // ResourceTypeRegistry
#include "../D3D12GraphicsLogicalDevice.h"
#include "../D3D12GAL.h" // D3D12GAL_LOGGER

#include <common/Logger.h> // LOG_ERROR_BREAK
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
			 }
		}
	};

	/*EmptyResult<std::string> result{registry.RegisterResourceType<BufferCreationDesc>({}, "D3D12 Buffer")};
	if (result.IsError())
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "{}", result.ErrorValue());
	}*/

	register_type.template operator()<BufferCreationDesc>(ResourceTypeCallbacks{}, "D3D12 Buffer");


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
