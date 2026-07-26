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
	enum class FloatingPointPrecision : std::uint8_t
	{
		FP_10_BITS,
		FP_HALF_16_BITS,
		FP_SINGLE_32_BITS,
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

	class EARENDIL_API GraphicsDeviceFeatures final
	{
	public:
		void Reset();
		bool IsCompatibleWith(const GraphicsDeviceFeatures& Requirements) const;

	public:
		GraphicsFeature<std::size_t> HardwareNodeCount{ "Physical Hardware Node Count" };
		GraphicsFeature<bool> SupportsDoubleFloat{ "Shader Supports IEEE754 Double Float" };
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
		GraphicsFeature<std::size_t>MaxSwapChainBufferCount{ "Maximum Number of Swap Chain Backbuffer Supported (inclusive)" };
	};

	// TODO : look at this https://d3d12infodb.boolka.dev/
}

#endif // EARENDIL_CORE_GRAPHICS_GRAPHICS_DEVICE_FEATURE_H