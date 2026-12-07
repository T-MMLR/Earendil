#include "D3D12ResourceTypes.h"

#include <common/Asserts.h> // ASSERT, ASSERT_N_EQUAL, ASSERT_EQUAL, UNREACHEABLE
#include <common/Logger.h> // LOG_ERROR_BREAK, LOG_INFO
#include <common/Bitflag.h> // HasFlag
#include <graphics/resources/private/ResourcePool.h> // ResourcePool for ResourceTypeRegistry
#include <graphics/resources/ResourceTypeRegistry.h> // ResourceTypeRegistry
#include <graphics/resources/ResourceManager.h> // ResourceTypeRegistry
#include <graphics/resources/types/Buffer.h> // BufferCreationDesc
#include <graphics/resources/types/Texture1D.h> // Texture1DCreationDesc
#include <graphics/resources/types/Texture2D.h> // Texture2DCreationDesc

#include <common/IncludeBeforeWindowsHeaders.h>

#include <common/Utils_Windows.h> // GetLastErrorCodeString

#include "../D3D12GraphicsLogicalDevice.h" // D3D12GraphicsLogicalDevice
#include "../D3D12GAL.h" // D3D12GAL_LOGGER
#include "../D3D12GALService.h" // D3D12GALService
#include "../DXGI/DXGIGraphicsDevice.h" // DXGIGraphicsDevice
#include "../DXGI/DXGIUtils.h" // MultisampleDescToDXGI_SAMPLE_DESC

#include <utility> // std::move


using namespace Earendil::D3D12GAL::Resources;
using namespace Earendil::Graphics::Resources;
using namespace std::string_literals;

namespace
{
	static bool AlwaysTrue()
	{
		return true;
	}

	static ::D3D12_HEAP_TYPE ResourceMemoryVisibilityToD3D12_HEAP_TYPE(ResourceMemoryVisibility MemoryVisibilityHint)
	{
		switch (MemoryVisibilityHint)
		{
		case ResourceMemoryVisibility::FASTEST_DEFAULT:
		case ResourceMemoryVisibility::GPU_ONLY:
			return ::D3D12_HEAP_TYPE_DEFAULT;
		case ResourceMemoryVisibility::UPLOAD_CPU_VISIBLE_TO_GPU:
			return ::D3D12_HEAP_TYPE_UPLOAD;
		case ResourceMemoryVisibility::READBACK_GPU_VISIBLE_TO_CPU:
			return ::D3D12_HEAP_TYPE_READBACK;
		case ResourceMemoryVisibility::CPU_VISIBLE_FASTEST_GPU:
			return ::D3D12_HEAP_TYPE_GPU_UPLOAD;
		default:
			UNREACHEABLE();
			return ::D3D12_HEAP_TYPE_DEFAULT;
		}
	}
}


D3D12ResourceTypes::D3D12ResourceTypes(D3D12GraphicsLogicalDevice& Owner) : Owner{ Owner }, RegisteredTypes{}
{
}

void D3D12ResourceTypes::RegisterD3D12ResourceTypes()
{
	UnregisterD3D12ResourceTypes();

	D3D12MemoryAllocator = nullptr;

	DXGIGraphicsDevice& dxgi_wrapper{ dynamic_cast<DXGIGraphicsDevice&>(Owner.GetUnderlyingGraphicsDevice()) };

	D3D12MA::ALLOCATOR_DESC allocator_desc{};
	allocator_desc.pDevice = Owner.GetD3D12Device().Get();
	allocator_desc.pAdapter = dxgi_wrapper.GetDXGIAdapter().Get();
	// D3D12MA_RECOMMENDED_ALLOCATOR_FLAGS doesn't seem to exist anymore
	allocator_desc.Flags = D3D12MA::ALLOCATOR_FLAG_DEFAULT_POOLS_NOT_ZEROED | D3D12MA::ALLOCATOR_FLAG_MSAA_TEXTURES_ALWAYS_COMMITTED;
	// The default value of 0 corresponds to D3D12MA_DEFAULT_BLOCK_SIZE (64MiB). The allocator will allocate blocks (= heaps) of that size and place resources inside.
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
		[this, &registry]<ResourceDescConcept ResourceDescT>(ResourceTypeCallbacks Callbacks, const char *Name) -> void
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

#define REGISTER_RESOURCE_TYPE(T, Name, ValidationFn, CreateFn, DestroyFn) register_type.template operator()<T>(ResourceTypeCallbacks{.IsResourceSupported=::AlwaysTrue, .ValidateCreateDesc=(ValidationFn), .CreateResource=(CreateFn), .DestroyResource=(DestroyFn)}, (Name))

	REGISTER_RESOURCE_TYPE(BufferCreationDesc, "D3D12 Buffer", ValidateBufferCreateDesc, CreateBuffer, DestroyGeneric);
	REGISTER_RESOURCE_TYPE(Texture1DCreationDesc, "D3D12 Texture1D", ValidateTexture1DCreateDesc, CreateTexture1D, DestroyGeneric);
	REGISTER_RESOURCE_TYPE(Texture2DCreationDesc, "D3D12 Texture2D", ValidateTexture2DCreateDesc, CreateTexture2D, DestroyGeneric);

#undef REGISTER_RESOURCE_TYPE

}

void D3D12ResourceTypes::UnregisterD3D12ResourceTypes()
{
	ResourceManager& manager{ Owner.GetResourceManager() };
	ResourceTypeRegistry& registry{ manager.GetResourceTypeRegistry() };

	for (const Guid& resource_type : RegisteredTypes)
	{
		std::ignore = registry.UnregisterResourceType(resource_type);
	}

	RegisteredTypes.clear();
}

Earendil::EmptyResult<std::string> D3D12ResourceTypes::ValidateBufferCreateDesc(Earendil::Graphics::IGraphicsLogicalDevice& Device, Guid ResourceTypeID, const void *CreateDesc)
{
	// TODO : if flag MSAA -> error
	ASSERT_EQUAL(ResourceTypeID, BufferCreationDesc::ResourceTypeID);
	ASSERT_N_EQUAL(CreateDesc, nullptr);

	const BufferCreationDesc *buffer_desc{ static_cast<const BufferCreationDesc*>(CreateDesc) };
	if (buffer_desc->SizeInBytes <= 0)
	{
		return Earendil::Error("The buffer size must be >= 1."s);
	}

	return Earendil::EmptyResult<std::string>();
}

void* D3D12ResourceTypes::CreateBuffer(Earendil::Graphics::IGraphicsLogicalDevice& Device, Guid ResourceTypeID, const void* CreateDesc)
{
	ASSERT_EQUAL(ResourceTypeID, BufferCreationDesc::ResourceTypeID);
	ASSERT_N_EQUAL(CreateDesc, nullptr);

	D3D12GraphicsLogicalDevice& d3d12_device{ dynamic_cast<D3D12GraphicsLogicalDevice&>(Device) };
	D3D12ResourceTypes& self{ d3d12_device.GetResourcesAllocator() };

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
	// Mandatory for buffers
	resource_desc.Layout = ::D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	resource_desc.Flags = FlagSelect(buffer_desc->UsageMask, BufferUsageFlags::ALLOW_UNORDERED_ACCESS_VIEW, ::D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, ::D3D12_RESOURCE_FLAG_NONE)
		| FlagSelect(buffer_desc->UsageMask, BufferUsageFlags::RAYTRACING_ACCELERATION_STRUCTURE, ::D3D12_RESOURCE_FLAG_RAYTRACING_ACCELERATION_STRUCTURE, ::D3D12_RESOURCE_FLAG_NONE);

	D3D12MA::ALLOCATION_DESC allocation_desc{};
	allocation_desc.HeapType = ResourceMemoryVisibilityToD3D12_HEAP_TYPE(buffer_desc->GetResourceMemoryVisibility());
	// TODO : implement the other flags
	allocation_desc.Flags = FlagSelect(buffer_desc->GetResourceFlags(), ResourceFlags::DEDICATED_ALLOCATION, D3D12MA::ALLOCATION_FLAG_COMMITTED, D3D12MA::ALLOCATION_FLAG_NONE);

	D3D12MA::Allocation* allocation;
	::HRESULT hr{ self.D3D12MemoryAllocator->CreateResource(
		&allocation_desc,
		&resource_desc,
		::D3D12_RESOURCE_STATE_COMMON, // Better and easier to put everything in the common state to start
		NULL,
		&allocation,
		IID_NULL, NULL) };

	// ID3D12Resource* res{ allocation->GetResource() };
	return allocation;
}

Earendil::EmptyResult<std::string> D3D12ResourceTypes::ValidateTexture1DCreateDesc(Earendil::Graphics::IGraphicsLogicalDevice& Device, Guid ResourceTypeID, const void *CreateDesc)
{
	// TODO : if flag MSAA check support with IGraphicsLogicalDevice
	ASSERT_EQUAL(ResourceTypeID, Texture1DCreationDesc::ResourceTypeID);
	ASSERT_N_EQUAL(CreateDesc, nullptr);

	const Texture1DCreationDesc *texture1D_desc{ static_cast<const Texture1DCreationDesc*>(CreateDesc) };

	if (!texture1D_desc->Format.IsValid())
	{
		return Earendil::Error("The Texture1D format must be valid."s);
	}

	const D3D12GALService *const instance{ D3D12GALService::GetInstance() };
	ASSERT_N_EQUAL(instance, nullptr);

	// TODO : test supports usage
	if (!instance->GetFormatInfo(texture1D_desc->Format.FormatLayout).SupportsValueType(texture1D_desc->Format.ValueType))
	{
		return Earendil::Error("The Texture1D format isn't supported."s);
	}

	if (texture1D_desc->Width <= 0)
	{
		return Earendil::Error("The Texture1D width must be >= 1."s);
	}

	return Earendil::EmptyResult<std::string>();
}

void* D3D12ResourceTypes::CreateTexture1D(Earendil::Graphics::IGraphicsLogicalDevice& Device, Guid ResourceTypeID, const void *CreateDesc)
{
	ASSERT_EQUAL(ResourceTypeID, Texture1DCreationDesc::ResourceTypeID);
	ASSERT_N_EQUAL(CreateDesc, nullptr);

	D3D12GraphicsLogicalDevice& d3d12_device{ dynamic_cast<D3D12GraphicsLogicalDevice&>(Device) };
	D3D12ResourceTypes& self{ d3d12_device.GetResourcesAllocator() };

	const Texture1DCreationDesc *texture1D_desc{ static_cast<const Texture1DCreationDesc*>(CreateDesc) };

	const D3D12GALService *const instance{ D3D12GALService::GetInstance() };
	ASSERT_N_EQUAL(instance, nullptr);

	::D3D12_RESOURCE_DESC resource_desc{};
	resource_desc.Dimension = ::D3D12_RESOURCE_DIMENSION_TEXTURE1D;
	// 0 (or D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT) is 64KiB or 4MiB for MSAA textures
	// Smaller alignments are possible : for textures with UNKNOWN layout (and no RT, depth-stencil flags) 4KiB alignment is allowed (or 64KiB for MSAA textures)
	resource_desc.Alignment = 0;
	resource_desc.Width = texture1D_desc->Width;
	resource_desc.Height = 1;
	resource_desc.DepthOrArraySize = texture1D_desc->ArraySize;
	resource_desc.MipLevels = texture1D_desc->MipLevels;
	resource_desc.Format = static_cast<::DXGI_FORMAT>(instance->GetFormatInfo(texture1D_desc->Format.FormatLayout).GetAPIEnumValue(texture1D_desc->Format.ValueType).value());
	// MSAA not supported for Texture1D
	resource_desc.SampleDesc.Count = 1;
	resource_desc.SampleDesc.Quality = 0;
	resource_desc.Layout = ::D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	resource_desc.Flags = ::D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

	D3D12MA::ALLOCATION_DESC allocation_desc{};
	allocation_desc.HeapType = ResourceMemoryVisibilityToD3D12_HEAP_TYPE(texture1D_desc->GetResourceMemoryVisibility());

	D3D12MA::Allocation *allocation;
	::HRESULT hr{ self.D3D12MemoryAllocator->CreateResource(
		&allocation_desc,
		&resource_desc,
		::D3D12_RESOURCE_STATE_COPY_DEST,
		NULL,
		&allocation,
		IID_NULL, NULL) };

	ID3D12Resource *res{ allocation->GetResource() };
	return allocation;
}

Earendil::EmptyResult<std::string> D3D12ResourceTypes::ValidateTexture2DCreateDesc(Earendil::Graphics::IGraphicsLogicalDevice& Device, Guid ResourceTypeID, const void *CreateDesc)
{
	ASSERT_EQUAL(ResourceTypeID, Texture2DCreationDesc::ResourceTypeID);
	ASSERT_N_EQUAL(CreateDesc, nullptr);

	const Texture2DCreationDesc *texture2D_desc{ static_cast<const Texture2DCreationDesc*>(CreateDesc) };

	if (!texture2D_desc->Format.IsValid())
	{
		return Earendil::Error("The Texture2D format must be valid."s);
	}

	const D3D12GALService *const instance{ D3D12GALService::GetInstance() };
	ASSERT_N_EQUAL(instance, nullptr);

	// TODO : test supports usage
	if (!instance->GetFormatInfo(texture2D_desc->Format.FormatLayout).SupportsValueType(texture2D_desc->Format.ValueType))
	{
		return Earendil::Error("The Texture2D format isn't supported."s);
	}

	if (texture2D_desc->Width <= 0)
	{
		return Earendil::Error("The Texture2D width must be >= 1."s);
	}

	if (texture2D_desc->Height <= 0)
	{
		return Earendil::Error("The Texture2D Height must be >= 1."s);
	}

	return Earendil::EmptyResult<std::string>();
}

void* D3D12ResourceTypes::CreateTexture2D(Earendil::Graphics::IGraphicsLogicalDevice& Device, Guid ResourceTypeID, const void *CreateDesc)
{
	ASSERT_EQUAL(ResourceTypeID, Texture2DCreationDesc::ResourceTypeID);
	ASSERT_N_EQUAL(CreateDesc, nullptr);

	D3D12GraphicsLogicalDevice& d3d12_device{ dynamic_cast<D3D12GraphicsLogicalDevice&>(Device) };
	D3D12ResourceTypes& self{ d3d12_device.GetResourcesAllocator() };

	const D3D12GALService *const instance{ D3D12GALService::GetInstance() };
	ASSERT_N_EQUAL(instance, nullptr);

	const Texture2DCreationDesc *texture2D_desc{ static_cast<const Texture2DCreationDesc*>(CreateDesc) };

	::D3D12_RESOURCE_DESC resource_desc{};
	resource_desc.Dimension = ::D3D12_RESOURCE_DIMENSION_TEXTURE1D;
	// 0 (or D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT) is 64KiB or 4MiB for MSAA textures
	// Smaller alignments are possible : for textures with UNKNOWN layout (and no RT, depth-stencil flags) 4KiB alignment is allowed (or 64KiB for MSAA textures)
	resource_desc.Alignment = 0;
	resource_desc.Width = texture2D_desc->Width;
	resource_desc.Height = texture2D_desc->Height;
	resource_desc.DepthOrArraySize = texture2D_desc->ArraySize;
	resource_desc.MipLevels = texture2D_desc->MipLevels;
	resource_desc.Format = static_cast<::DXGI_FORMAT>(instance->GetFormatInfo(texture2D_desc->Format.FormatLayout).GetAPIEnumValue(texture2D_desc->Format.ValueType).value());
	if (texture2D_desc->Multisample.has_value())
	{
		resource_desc.SampleDesc = MultisampleDescToDXGI_SAMPLE_DESC(texture2D_desc->Multisample.value());
	}
	else
	{
		resource_desc.SampleDesc.Count = 1;
		resource_desc.SampleDesc.Quality = 0;
	}

	resource_desc.Layout = ::D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	resource_desc.Flags = ::D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

	D3D12MA::ALLOCATION_DESC allocation_desc{};
	allocation_desc.HeapType = ResourceMemoryVisibilityToD3D12_HEAP_TYPE(texture2D_desc->GetResourceMemoryVisibility());

	D3D12MA::Allocation *allocation;
	::HRESULT hr{ self.D3D12MemoryAllocator->CreateResource(
		&allocation_desc,
		&resource_desc,
		::D3D12_RESOURCE_STATE_COPY_DEST,
		NULL,
		&allocation,
		IID_NULL, NULL) };

	ID3D12Resource *res{ allocation->GetResource() };
	return allocation;
}

void D3D12ResourceTypes::DestroyGeneric([[maybe_unused]] Earendil::Graphics::IGraphicsLogicalDevice&, Guid, void *Resource)
{
	ASSERT_N_EQUAL(Resource, nullptr);

	D3D12MA::Allocation *allocation{ static_cast<D3D12MA::Allocation*>(Resource) };
	// Will also release the D3D12 resource
	allocation->Release();
}
