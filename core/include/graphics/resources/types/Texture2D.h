#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_TEXTURE_2D_H
#define EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_TEXTURE_2D_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <graphics/resources/ResourceCreationDesc.h> // ResourceDescConcept, BaseCreationDesc
#include <graphics/Multisample.h> // MultisampleDesc

#include <common/Guid.h>
#include <graphics/ResourceFormat.h> // ResourceFormat

#include <string> // std::string
#include <cstddef> // std::size_t
#include <optional> // std::optional, std::nullopt

namespace Earendil::Graphics::Resources
{
	/**
	 * D3D12 : D3D12_RESOURCE_DESC or CD3DX12_RESOURCE_DESC (and D3D12_RESOURCE_DESC1 or CD3DX12_RESOURCE_DESC1)
	 * 
	 * With Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D
	 * 
	 * Supports texture arrays (HLSL : Texture2DArray, D3D12 SRV : TEXTURE_2D_ARRAY_SRV).
	 * Supports mipmap levels.
	 * Supports MSAA.
	 * Supports render targets.
	 */
	class EARENDIL_API Texture2DCreationDesc : public BaseCreationDesc
	{
	public:
		static inline Earendil::Guid ResourceTypeID{ "Texture2D" };
		static inline ResourceKind Kind{ ResourceKind::TEXTURE };

		ResourceFormat Format;

		/**
		 * @brief Width of the texture, in texels, must be at least 1.
		 */
		std::size_t Width;

		/**
		 * @brief Height of the texture, in texels, must be at least 1.
		 */
		std::size_t Height;

		/**
		 * @brief Number of mips, must be at least 1.
		 */
		std::size_t MipLevels;

		/**
		 * @brief Size of the texture array size, must be at least 1.
		 */
		std::size_t ArraySize;
		
		std::optional<MultisampleDesc> Multisample;
		

	public:
		Texture2DCreationDesc([[maybe_unused]] std::string ResourceDebugName) noexcept;
		Texture2DCreationDesc([[maybe_unused]] std::string ResourceDebugName, ResourceFormat Format, std::size_t Width, std::size_t Height, std::size_t MipLevels, std::size_t ArraySize = 1, std::optional<MultisampleDesc> Multisample = std::nullopt) noexcept;

		bool HasMultisample() const;
	};

	static_assert(ResourceDescConcept<Texture2DCreationDesc>);

	using Texture2DHandle = TypedResourceHandle<Texture2DCreationDesc>;

	/*constexpr Texture2DCreationDesc MakeTexture2D([[maybe_unused]] std::string ResourceDebugName, ResourceFormat Format, std::size_t Width, std::size_t Height);
	constexpr Texture2DCreationDesc MakeTexture2DArray([[maybe_unused]] std::string ResourceDebugName, ResourceFormat Format, std::size_t Width, std::size_t Height, std::size_t ArraySize);
	constexpr Texture2DCreationDesc MakeTexture2DMultiSample([[maybe_unused]] std::string ResourceDebugName, ResourceFormat Format, std::size_t Width, std::size_t Height, MultisampleDesc Multisample);
	constexpr Texture2DCreationDesc MakeTexture2DMultiSampleArray([[maybe_unused]] std::string ResourceDebugName, ResourceFormat Format, std::size_t Width, std::size_t Height, MultisampleDesc Multisample, std::size_t ArraySize);*/
}

#endif // EARENDIL_CORE_GRAPHICS_RESOURCES_TYPES_TEXTURE_2D_H