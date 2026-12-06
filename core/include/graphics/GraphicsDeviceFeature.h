#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_GRAPHICS_DEVICE_FEATURE_H
#define EARENDIL_CORE_GRAPHICS_GRAPHICS_DEVICE_FEATURE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Asserts.h> // ASSERT_EQUAL_DEBUG
#include <memory> // std::shared_ptr
#include <string> // std::string
#include <string_view> // std::string_view
#include <cstddef> // std::size_t, std::int8_t
#include <optional> // std::optional, std::nullopt
#include <array> // std::to_array

namespace Earendil::Graphics
{
	/**
	 * @brief Supported types of floating point precisions for shader and ML operations.
	 */
	enum class FloatingPointPrecision : std::uint8_t
	{
		FP_10_BITS,
		/**
		 * @brief IEEE-754 "half" precision floating point, 16 bits (FP16, binary16).
		 */
		FP_HALF_16_BITS,
		/**
		 * @brief IEEE-754 single precision floating point, 32 bits.
		 */
		FP_SINGLE_32_BITS,
		/**
		 * @brief IEEE-754 double precision floating point, 64 bits.
		 */
		FP_DOUBLE_64_BITS,
	};

	template<typename T>
	struct GraphicsFeature final
	{
	public:
		using Type = T;

		explicit GraphicsFeature(const std::string& FeatureName) : FeatureName{FeatureName}, Value{ std::nullopt }
		{}

		void Set(T&& NewValue)
		{
			Value = NewValue;
		}

		void Reset()
		{
			Value = std::nullopt;
		}

		[[nodiscard]] bool IsSet() const
		{
			return Value.has_value();
		}

		[[nodiscard]] std::string_view GetFeatureName() const
		{
			return FeatureName;
		}

		[[nodiscard]] std::optional<Type> GetValue() const
		{
			return Value;
		}

		[[nodiscard]] bool IsCompatibleWith(const GraphicsFeature<T>& Requirement) const
		{
			ASSERT_EQUAL_DEBUG(GetFeatureName(), Requirement.GetFeatureName());
			if (Requirement.IsSet())
			{
				if (IsSet())
				{
					return GetValue() >= Requirement.GetValue();
				}
				else
				{
					return false;
				}
			}
			// If the requirement is not set consider this feature/capability as compatible
			return true;
		}

	private:
		std::string FeatureName;
		std::optional<Type> Value;
	};

	/**
	 * @brief This class stores graphics hardware features and capabilities.
	 * You can use this class querying or requesting.
	 * Most of the time, you can obtain it from the graphics device, and query (read) its capabilities.
	 * 
	 * You can also create your own, specify your wanted values, to request any graphics device to be compatible with your requirements.
	 * 
	 * D3D12 : CD3DX12FeatureSupport (see : https://devblogs.microsoft.com/directx/introducing-a-new-api-for-checking-feature-support-in-direct3d-12/)
	 */
	class EARENDIL_API GraphicsDeviceFeatures final
	{
	public:
		void Reset();
		bool IsCompatibleWith(const GraphicsDeviceFeatures& Requirements) const;

	public:
		// Used in multi-GPU setups (NVIDIA SLI or AMD Crossfire), number of physical GPUs
		GraphicsFeature<std::size_t> HardwareNodeCount{ "Physical Hardware Node Count" };
		GraphicsFeature<bool> SupportsDoubleFloat{ "Shader Supports IEEE754 Double Float" };
		// Allows logic/bitwise operations (D3D12 : D3D12_LOGIC_OP) during the output merger stage, instead of the default blending operations. This is usually restricted to UINT/SINT render targets.
		GraphicsFeature<bool> SupportsOutputMergerLogicOp{ "Output Merger Step Supports Logic Operations in Blend State" };
		GraphicsFeature<FloatingPointPrecision> MinimumSupportedShaderPrecision{ "Minimum Shader Supported Floating-Point Precision" };
		/**
		 * @brief In HLSL, SV_StencilRef system value output, in a fragment shader.
		 */
		GraphicsFeature<bool> SupportsShaderStencilRefAccess{ "Shader Supports Reading and Writing Stencil Ref Value" };
		/**
		 * @brief In HLSL : RWTexture2D<...>
		 * See : https://microsoft.github.io/DirectX-Specs/d3d/UAVTypedLoad.html
		 */
		GraphicsFeature<bool> SupportsShaderTypedUAVLoad{ "Shader Supports Typed UAV Load" };
		GraphicsFeature<bool> SupportsRasterizerOrderedViews{ "Shader Supports Rasterizer Ordered Views (ROV)" };

		/**
		 * @brief Platform type NUMA (Non Unified Memory Access) or UMA (Unified Memory Access).
		 * Generally :
		 * - Discrete devices are NUMA, they have their own separate RAM
		 * - Integrated devices/consoles are UMA
		 * 
		 * This is important for managing residency.
		 * D3D : D3D12_FEATURE_DATA_ARCHITECTURE and D3D12_FEATURE_DATA_ARCHITECTURE1 (preferred)
		 * See : https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ns-d3d12-d3d12_feature_data_architecture#remarks
		 */
		GraphicsFeature<bool> IsUMA{ "Device Supports Unified Memory Access" };
		/**
		 * D3D : constant DXGI_MAX_SWAP_CHAIN_BUFFERS
		 * Vulkan : vkGetPhysicalDeviceSurfaceCapabilitiesKHR and vkGetPhysicalDeviceSurfaceCapabilitiesKHR
		 */
		GraphicsFeature<std::size_t> MaxSwapChainBufferCount{ "Maximum Number of Swap Chain Backbuffer Supported (inclusive)" };
		/**
		 * D3D : Always true on D3D12, but check with the IGraphicsLogicalDevice for format and sample count specific quality support.
		 * Vulkan : VkPhysicalDeviceProperties::limits (framebufferColorSampleCounts, framebufferDepthSampleCounts, framebufferStencilSampleCounts, framebufferNoAttachmentsSampleCounts, sampledImageColorSampleCounts, sampledImageIntegerSampleCounts, sampledImageDepthSampleCounts, sampledImageStencilSampleCounts, storageImageSampleCounts)
		 */
		GraphicsFeature<bool> SupportsMultisampling{ "Device Supports Multisampling" };
		GraphicsFeature<bool> TileBasedRenderer{ "Tile Based Renderer" };
		/**
		 * @brief 
		 * 
		 * See SynchronizationCommon.h Dependency::DependencyType
		 * 
		 * D3D : always true, whether Enhanced Barriers or Legacy Barriers is supported.
		 * Vulkan : 1.0+ uses vkCmdSetEvent/vkCmdWaitEvents and VK_KHR_Synchronization2 (Vulkan 1.3) introduces vkCmdSetEvent2/vkCmdWaitEvents2 which can be tested with 
		 *          VkPhysicalDeviceVulkan13Features::synchronization2 (Vulkan 1.3) or VK_KHR_Synchronization2 in vkEnumerateDeviceExtensionProperties (Vulkan 1.1 or 1.2)
		 *          Not supported for transfer only (copy) queues.
		 * 
		 * Metal4 : always true, barriers
		 */
		GraphicsFeature<bool> SupportsSplitResourceBarriers{ "Supports Split Resource Barriers" };
	};

	// TODO : look at this https://d3d12infodb.boolka.dev/
}

#endif // EARENDIL_CORE_GRAPHICS_GRAPHICS_DEVICE_FEATURE_H