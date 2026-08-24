#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_BUFFER_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_BUFFER_H

#include <graphics/resources/ResourceCreationDesc.h> // BaseCreationDesc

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
		std::size_t SizeInBytes;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_BUFFER_H