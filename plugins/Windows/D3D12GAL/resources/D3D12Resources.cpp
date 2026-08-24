#include "D3D12Resources.h"

#include <graphics/resources/ResourceTypeRegistry.h> // ResourceTypeRegistry
#include "../D3D12GraphicsLogicalDevice.h"

#include <graphics/resources/types/Buffer.h> // BufferCreationDesc

using namespace Earendil::D3D12GAL::Resources;
using namespace Earendil::Graphics::Resources;

D3D12Resources::D3D12Resources(D3D12GraphicsLogicalDevice& Owner) : Owner{ Owner }
{
}

D3D12Resources::~D3D12Resources() noexcept
{
	UnregisterD3D12Resources();
}

void D3D12Resources::RegisterD3D12Resources()
{
	ResourceManager& manager{ Owner.GetResourceManager() };
	ResourceTypeRegistry& registry{ manager.GetResourceTypeRegistry() };
	registry.RegisterResourceType<BufferCreationDesc>({}, "D3D12 Buffer");
}

void D3D12Resources::UnregisterD3D12Resources()
{
}
