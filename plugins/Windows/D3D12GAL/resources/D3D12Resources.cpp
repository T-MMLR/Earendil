#include "D3D12Resources.h"

#include <common/Asserts.h> // ASSERT
#include <common/Logger.h> // LOG_ERROR_BREAK, LOG_INFO
#include <graphics/resources/ResourceTypeRegistry.h> // ResourceTypeRegistry
#include <graphics/resources/ResourceManager.h> // ResourceTypeRegistry
#include <graphics/resources/types/Buffer.h> // BufferCreationDesc

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <common/Utils_Windows.h> // GetLastErrorCodeString

#include "../D3D12GraphicsLogicalDevice.h"
#include "../D3D12GAL.h" // D3D12GAL_LOGGER
#include "../DXGI/DXGIGraphicsDevice.h" // DXGIGraphicsDevice

#include <D3D12MemAlloc.h> // D3D12MemoryAllocator library

#include <utility> // std::move


using namespace Earendil::D3D12GAL::Resources;
using namespace Earendil::Graphics::Resources;

static bool AlwaysTrue()
{
	return true;
}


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

	D3D12MemoryAllocator = nullptr;

	DXGIGraphicsDevice& dxgi_wrapper{ dynamic_cast<DXGIGraphicsDevice &>(Owner.GetUnderlyingGraphicsDevice()) };

	D3D12MA::ALLOCATOR_DESC allocator_desc{};
	allocator_desc.pDevice = Owner.GetD3D12Device().Get();
	allocator_desc.pAdapter = dxgi_wrapper.GetDXGIAdapter().Get();
	// D3D12MA_RECOMMENDED_ALLOCATOR_FLAGS doesn't seem to exist anymore
	allocator_desc.Flags = D3D12MA::ALLOCATOR_FLAG_DEFAULT_POOLS_NOT_ZEROED | D3D12MA::ALLOCATOR_FLAG_MSAA_TEXTURES_ALWAYS_COMMITTED;
	// The default value of 0 corresponds to D3D12MA_DEFAULT_BLOCK_SIZE (64MiB). The allocator will allocate blocks (= heaps) of that size and place resoures inside.
	allocator_desc.PreferredBlockSize = 0;

	if (const ::HRESULT result{ D3D12MA::CreateAllocator(&allocator_desc, &D3D12MemoryAllocator) }; FAILED(result))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "D3D12MA::CreateAllocator failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}

	ResourceManager& manager{ Owner.GetResourceManager() };
	ResourceTypeRegistry& registry{ manager.GetResourceTypeRegistry() };
	
	auto register_type{
		[this, &registry]<ResourceCreationDesc ResourceDescT>(ResourceTypeCallbacks Callbacks, const char *Name) -> void
		{
			ASSERT(Callbacks.IsValid());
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

#define REGISTER_RESOURCE_TYPE(T, Name) register_type.template operator()<T>(ResourceTypeCallbacks{.IsResourceSupported=::AlwaysTrue, .CreateResource=nullptr, .DestroyResource=nullptr}, (Name));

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
