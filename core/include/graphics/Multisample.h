#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_MULTISAMPLE_H
#define EARENDIL_CORE_GRAPHICS_MULTISAMPLE_H

#include <cstdint> // std::uint32_t
#include <bit> // std::has_single_bit
#include <optional> // std::optional

namespace Earendil::Graphics
{

	/**
	 * @brief Describles multisampling samples of a texture.
	 * 
	 * D3D12 : DXGI_SAMPLE_DESC (and D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS for max quality level)
	 * Supported on :
	 * - 2D textures without mip maps
	 * - Set as render targets
	 * Vulkan : VkPipelineMultisampleStateCreateInfo
	 */
	class MultisampleDesc
	{
	public:
		// TODO : limit to power of two values
		/**
		 * @brief Rasterization samples count. Must be at least 1 and power of two.
		 * 
		 * Vulkan : VkSampleCountFlagBits (1, 2, 4, 8, 16, 32, 64) fixed enumeration
		 * Metal : See supportsTextureSampleCount (1, 1, 4, 8 can be supported)
		 */
		std::uint32_t Samples;
		/**
		 * @brief Quality level. Must be first queried with the logical device : some resource formats don't support the same number of quality levels as others.
		 */
		std::uint32_t Quality;

	public:
		inline bool IsValid() const
		{
			return std::has_single_bit(Samples) && Quality > 0;
		}
	};

	// IsValid should return false
	constexpr MultisampleDesc NO_MULTISAMPLE{ .Samples = 1u, .Quality = 0u };

	template<std::uint32_t Samples> // Add a requires clause for power of two
	class MultisampleRasterizationDesc
	{
	public:
		MultisampleDesc SampleDesc;
		std::optional<std::array<bool, Samples>> SampleOffsets;
		/**
		 * @brief 1 pixel shader invokation per sample (= Super Sampling)
		 * 
		 * Vulkan : sampleShadingEnable in VkPipelineMultisampleStateCreateInfo
		 * D3D12 : no way to enable it, but you can fake it by adding an attribute with SV_SampleIndex to the pixel shader input to force its evaluation, or adding a "sample" attribute modifier
		 * 
		 * This will conflict with VRS
		 */
		bool EnablePerSampleShading;
		/**
		 * @brief 
		 * 
		 * Vulkan : alphaToCoverageEnable in VkPipelineMultisampleStateCreateInfo
		 * 
		 */
		bool EnableAlphaToCoverage;
	};

	// D3D12_SAMPLE_POSITION
}

#endif // EARENDIL_CORE_GRAPHICS_MULTISAMPLE_H