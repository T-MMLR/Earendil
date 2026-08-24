#include "D3D12Resources.h"

#include <graphics/resources/ResourceTypeRegistry.h> // ResourceTypeRegistry

using namespace Earendil::D3D12GAL::Resources;

D3D12Resources::D3D12Resources(D3D12GraphicsLogicalDevice& Owner) : Owner{ Owner }
{
}

D3D12Resources::~D3D12Resources() noexcept
{
	UnregisterD3D12Resources();
}

void D3D12Resources::RegisterD3D12Resources()
{
	// Owner.Get
}

void D3D12Resources::UnregisterD3D12Resources()
{
}
