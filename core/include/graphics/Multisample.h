#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_MULTISAMPLE_H
#define EARENDIL_CORE_GRAPHICS_MULTISAMPLE_H

#include <math/ScalarRange.h> // ScalarRangeInclusive

#include <cstdint> // std::uint32_t
#include <bit> // std::has_single_bit
#include <optional> // std::optional
#include <vector> // std::vector
#include <utility> // std::pair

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
		/**
		 * @brief Rasterization samples count. Must be at least 1 and power of two.
		 * 
		 * Vulkan : VkSampleCountFlagBits (1, 2, 4, 8, 16, 32, 64) fixed enumeration
		 * Metal : See supportsTextureSampleCount (1, 1, 4, 8 can be supported)
		 */
		std::uint32_t Samples;
		/**
		 * @brief Quality level. Must be first queried with the logical device : some resource formats don't support the same number of quality levels as others.
		 * 
		 * D3D12 : DXGI_SAMPLE_DESC::Quality
		 * Vulkan : ignored
		 */
		std::uint32_t Quality;

	public:
		constexpr bool IsValid() const
		{
			// Power of two samples count (and > 0)
			return std::has_single_bit(Samples) && Quality > 0;
		}
	};

	// IsValid should return false
	constexpr MultisampleDesc NO_MULTISAMPLE{ .Samples = 1u, .Quality = 0u };

	class MultisampleRasterizationDesc
	{
	public:
		MultisampleDesc SampleDesc;
		/**
		 * @brief Rasterizer programmable sample position offsets.
		 * 
		 * D312 : array of D3D12_SAMPLE_POSITION, set in ID3D12GraphicsCommandList2::SetSamplePositions
		 * See : https://microsoft.github.io/DirectX-Specs/d3d/ProgrammableSamplePositions.html
		 * 
		 * Vulkan : VK_EXT_sample_locations with vkCmdSetSampleLocationsEXT and VkSampleLocationsInfoEXT
		 */
		std::optional<std::vector<std::pair<float, float>>> SampleOffsets;
		/**
		 * @brief Regular MSAA invokes the pixel shader once per fragment (attributes interpolated to the center of the fragment) when the triangle ovelaps at least one subsample.
		 * The output value of the pixel shader is then propagated to the covered subsamples.
		 * Using "per-sample shading", we can have pixel shader invokations per sample (= Super Sampling).
		 * 
		 * Previously a boolean :
		 * bool EnablePerSampleShading;
		 * 
		 * Vulkan : sampleShadingEnable and minSampleShading in VkPipelineMultisampleStateCreateInfo (and also when using builtin decorators "SampleId" or "SamplePosition" input variable in a shader).
		 * - minSampleShading [0 ; 1] controls the minimum percentage of subsamples for which pixel shader is invoked.
		 * - At least one pixel shader invokation will happen (even if trying to set minSampleShading to 0)
		 * - If using builtin decorators "SampleId" or "SamplePosition" on input variable, it will force 1 pixel shader invokation per subsamble, ignoring minSampleShading
		 * D3D12 : no way to enable it, but you can fake it by adding an attribute with SV_SampleIndex to the pixel shader input to force 100% its evaluation, or adding a "sample" attribute modifier
		 * 
		 * This will conflict with VRS
		 * See : https://docs.vulkan.org/spec/latest/chapters/primsrast.html#primsrast-sampleshading
		 */
		Earendil::Math::ScalarRangeInclusive<float, 0.0f, 1.0f> PixelShadingPerSampleInvocationFraction{ 0.0f };

		/**
		 * @brief 
		 * 
		 * Vulkan : alphaToCoverageEnable in VkPipelineMultisampleStateCreateInfo
		 * - Also exposes alphaToOneEnable which forces the first color attachment output of the pixel shader to have an alpha value of 1 for blending, AFTER alpha to coverage has been written
		 * - This allows to use any alpha value, benefit from correct coverage representation with alpha to coverage, without influencing color blending in the written subsamples, forcing the alpha value to 1 afterwards
		 * We should be using both at the same time.
		 * - Query the support using VkPhysicalDeviceFeatures::alphaToOne
		 */
		bool EnableAlphaToCoverage;

	public:
		inline bool IsPerSampleShadingEnabled() const
		{
			return PixelShadingPerSampleInvocationFraction.Value > 0.0f;
		}
	};

	// D3D12_SAMPLE_POSITION
}

#endif // EARENDIL_CORE_GRAPHICS_MULTISAMPLE_H