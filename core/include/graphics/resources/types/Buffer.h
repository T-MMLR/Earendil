#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_BUFFER_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_BUFFER_H

#include <graphics/resources/ResourceCreationDesc.h> // ResourceCreationDesc, BaseCreationDesc

#include <common/Guid.h>

#include <string> // std::string
#include <cstddef> // std::size_t

namespace Earendil::Graphics::Resources
{
	/**
	 * D3D12 : D3D12_RESOURCE_DESC or CD3DX12_RESOURCE_DESC
	 */
	class BufferCreationDesc : public BaseCreationDesc
	{
	public:
		static inline Earendil::Guid ResourceTypeID{ "Buffer" };

		std::size_t SizeInBytes;

	public:
		BufferCreationDesc([[maybe_unused]] std::string ResourceDebugName) noexcept;
		BufferCreationDesc([[maybe_unused]] std::string ResourceDebugName, std::size_t BufferSizeInBytes) noexcept;
	};

	static_assert(ResourceCreationDesc<BufferCreationDesc>);
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_BUFFER_H