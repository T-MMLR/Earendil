#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_BUFFER_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_BUFFER_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <graphics/resources/ResourceCreationDesc.h> // ResourceDescConcept, BaseCreationDesc, TypedResourceHandle

#include <common/Guid.h>

#include <string> // std::string
#include <cstddef> // std::size_t

namespace Earendil::Graphics::Resources
{
	/**
	 * D3D12 : D3D12_RESOURCE_DESC or CD3DX12_RESOURCE_DESC (and D3D12_RESOURCE_DESC1 and CD3DX12_RESOURCE_DESC1)
	 */
	class EARENDIL_API BufferCreationDesc : public BaseCreationDesc
	{
	public:
		static inline Earendil::Guid ResourceTypeID{ "Buffer" };
		static inline ResourceKind Kind{ ResourceKind::BUFFER };

		std::size_t SizeInBytes;

	public:
		BufferCreationDesc([[maybe_unused]] std::string ResourceDebugName) noexcept;
		BufferCreationDesc([[maybe_unused]] std::string ResourceDebugName, std::size_t BufferSizeInBytes) noexcept;
	};

	static_assert(ResourceDescConcept<BufferCreationDesc>);

	using BufferHandle = TypedResourceHandle<BufferCreationDesc>;
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_BUFFER_H