#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_RESOURCES_D3D12_RESOURCE_TYPES_H
#define EARENDIL_PLUGINS_D3D12_GAL_RESOURCES_D3D12_RESOURCE_TYPES_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/Result.h> // EmptyResult
#include <common/Guid.h> // Guid
#include <common/NonCopyable.h> // NonCopyable

#include <common/IncludeBeforeWindowsHeaders.h>

#include <D3D12MemAlloc.h> // D3D12MemoryAllocator library

#include <vector> // std::vector

#include <wrl.h> // ComPtr

using Microsoft::WRL::ComPtr;


namespace Earendil::Graphics
{
	class IGraphicsLogicalDevice;
}

namespace Earendil::D3D12GAL
{
	class D3D12GraphicsLogicalDevice;
}

namespace Earendil::D3D12GAL::Resources
{
	// It is non copyable as it owns resource type registries and it doesn't make sense to copy it
	// It also avoids initializing a variable of type D3D12ResourceTypes (without ref qualifier) from D3D12GraphicsLogicalDevice::GetResourcesAllocator
	class D3D12ResourceTypes : public Earendil::NonCopyable
	{
	public:
		D3D12ResourceTypes(D3D12GraphicsLogicalDevice& Owner);
		~D3D12ResourceTypes() noexcept = default;
		void RegisterD3D12ResourceTypes();

	private:
		void UnregisterD3D12ResourceTypes();

		static Earendil::EmptyResult<std::string> ValidateBufferCreateDesc(Earendil::Graphics::IGraphicsLogicalDevice& Device, Guid ResourceTypeID, const void *CreateDesc);
		static void* CreateBuffer(Earendil::Graphics::IGraphicsLogicalDevice& Device, Guid ResourceTypeID, const void *CreateDesc);

		static Earendil::EmptyResult<std::string> ValidateTexture1DCreateDesc(Earendil::Graphics::IGraphicsLogicalDevice& Device, Guid ResourceTypeID, const void *CreateDesc);
		static void *CreateTexture1D(Earendil::Graphics::IGraphicsLogicalDevice &Device, Guid ResourceTypeID, const void *CreateDesc);

		static Earendil::EmptyResult<std::string> ValidateTexture2DCreateDesc(Earendil::Graphics::IGraphicsLogicalDevice& Device, Guid ResourceTypeID, const void *CreateDesc);
		static void *CreateTexture2D(Earendil::Graphics::IGraphicsLogicalDevice &Device, Guid ResourceTypeID, const void *CreateDesc);
		
		static void DestroyGeneric(Earendil::Graphics::IGraphicsLogicalDevice &Device, Guid ResourceTypeID, void *Resource);

	private:
		D3D12GraphicsLogicalDevice& Owner;
		std::vector<Earendil::Guid> RegisteredTypes;
		::ComPtr<D3D12MA::Allocator> D3D12MemoryAllocator;
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_RESOURCES_D3D12_RESOURCE_TYPES_H