#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_TEXTURE_1D_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_TEXTURE_1D_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <graphics/resources/ResourceCreationDesc.h> // ResourceDescConcept, BaseCreationDesc

#include <common/Guid.h>
#include <graphics/ResourceFormat.h> // ResourceFormat

#include <string> // std::string
#include <cstddef> // std::size_t

namespace Earendil::Graphics::Resources
{
	/**
	 * D3D12 : D3D12_RESOURCE_DESC or CD3DX12_RESOURCE_DESC (and D3D12_RESOURCE_DESC1 or CD3DX12_RESOURCE_DESC1)
	 * 
	 * With Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE1D
	 * 
	 * Supports texture arrays (HLSL : Texture1DArray, D3D12 SRV : TEXTURE_1D_ARRAY_SRV)
	 * Supports mipmap levels.
	 * Doesn't support MSAA.
	 * Supports render targets.
	 */
	class EARENDIL_API Texture1DCreationDesc : public BaseCreationDesc
	{
	public:
		static inline Earendil::Guid ResourceTypeID{ "Texture1D" };
		static inline ResourceKind Kind{ ResourceKind::TEXTURE };

		ResourceFormat Format;

		/**
		 * @brief Width of the texture, in texels, must be at least 1.
		 */
		std::size_t Width;

		/**
		 * @brief Number of mips, must be at least 1.
		 */
		std::size_t MipLevels;

		/**
		 * @brief Size of the texture array size, must be at least 1.
		 */
		std::size_t ArraySize;
		

	public:
		Texture1DCreationDesc([[maybe_unused]] std::string ResourceDebugName) noexcept;
		Texture1DCreationDesc([[maybe_unused]] std::string ResourceDebugName, ResourceFormat Format, std::size_t Width, std::size_t MipLevels, std::size_t ArraySize=1) noexcept;
	};

	static_assert(ResourceDescConcept<Texture1DCreationDesc>);

	using Texture1DHandle = TypedResourceHandle<Texture1DCreationDesc>;

	// Provide some shorthand utility functions for creating Texture1DCreationDesc
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_TEXTURE_1D_H