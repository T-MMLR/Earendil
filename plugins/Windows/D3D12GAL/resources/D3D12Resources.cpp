#include "D3D12Resources.h"

#include <common/Asserts.h> // ASSERT, ASSERT_N_EQUAL, ASSERT_EQUAL
#include <common/Logger.h> // LOG_ERROR_BREAK, LOG_INFO
#include <graphics/resources/private/ResourcePool.h> // ResourcePool for ResourceTypeRegistry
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

#include "../D3D12GraphicsLogicalDevice.h" // D3D12GraphicsLogicalDevice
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

	DXGIGraphicsDevice& dxgi_wrapper{ dynamic_cast<DXGIGraphicsDevice&>(Owner.GetUnderlyingGraphicsDevice()) };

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

	ASSERT_N_EQUAL(D3D12MemoryAllocator, nullptr);

	ResourceManager& manager{ Owner.GetResourceManager() };
	ResourceTypeRegistry& registry{ manager.GetResourceTypeRegistry() };
	
	auto register_type{
		[this, &registry]<ResourceCreationDesc ResourceDescT>(ResourceTypeCallbacks Callbacks, const char *Name) -> void
		{
			ASSERT(Callbacks.IsValid());
			EmptyResult<std::string> result{ registry.RegisterResourceType<ResourceDescT>(std::move(Callbacks), Name) };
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

#define REGISTER_RESOURCE_TYPE(T, Name) register_type.template operator()<T>(ResourceTypeCallbacks{.IsResourceSupported=::AlwaysTrue, .CreateResource=CreateBuffer, .DestroyResource=DestroyBuffer}, (Name))

	REGISTER_RESOURCE_TYPE(BufferCreationDesc, "D3D12 Buffer");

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

void* D3D12Resources::CreateBuffer(Earendil::Graphics::IGraphicsLogicalDevice& Device, Guid ResourceTypeID, const void* CreateDesc)
{
	ASSERT_EQUAL(ResourceTypeID, BufferCreationDesc::ResourceTypeID);
	ASSERT_N_EQUAL(CreateDesc, nullptr);

	D3D12GraphicsLogicalDevice& d3d12_device{ dynamic_cast<D3D12GraphicsLogicalDevice&>(Device) };
	D3D12Resources self{ d3d12_device.GetResourcesAllocator() };

	const BufferCreationDesc* buffer_desc{ static_cast<const BufferCreationDesc*>(CreateDesc) };

	::D3D12_RESOURCE_DESC resource_desc{};
	resource_desc.Dimension = ::D3D12_RESOURCE_DIMENSION_BUFFER;
	// 0 (or D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT) is 64KiB or 4MiB for MSAA textures
	// Smaller alignments are possible : for textures with UNKNOWN layout (and no RT, depth-stencil flags) 4KiB alignment is allowed (or 64KiB for MSAA textures)
	resource_desc.Alignment = 0;
	resource_desc.Width = 1024;
	resource_desc.Height = 1;
	resource_desc.DepthOrArraySize = 1;
	resource_desc.MipLevels = 1;
	resource_desc.SampleDesc.Count = 1;
	resource_desc.SampleDesc.Quality = 0;
	resource_desc.Layout = ::D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	resource_desc.Flags = ::D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

	D3D12MA::ALLOCATION_DESC allocation_desc{};
	allocation_desc.HeapType = ::D3D12_HEAP_TYPE_DEFAULT;

	D3D12MA::Allocation* allocation;
	::HRESULT hr{ self.D3D12MemoryAllocator->CreateResource(
		&allocation_desc,
		&resource_desc,
		::D3D12_RESOURCE_STATE_COPY_DEST,
		NULL,
		&allocation,
		IID_NULL, NULL) };

	ID3D12Resource* res{ allocation->GetResource() };
	return allocation;
}

void D3D12Resources::DestroyBuffer([[maybe_unused]] Earendil::Graphics::IGraphicsLogicalDevice&, Guid ResourceTypeID, void* Resource)
{
	ASSERT_EQUAL(ResourceTypeID, BufferCreationDesc::ResourceTypeID);
	ASSERT_N_EQUAL(Resource, nullptr);

	D3D12MA::Allocation* allocation{ static_cast<D3D12MA::Allocation*>(Resource) };
	// Will also release the D3D12 resource
	allocation->Release();
}
