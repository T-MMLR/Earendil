#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_GRAPHICS_DEVICE_FEATURE_H
#define EARENDIL_CORE_GRAPHICS_GRAPHICS_DEVICE_FEATURE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <memory> // std::shared_ptr
#include <string> // std::string
#include <cstddef> // std::size_t, std::int8_t
#include <optional> // std::optional, std::nullopt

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

		GraphicsFeature(const GraphicsFeature&) = delete;
		GraphicsFeature(GraphicsFeature&&) = delete;

		GraphicsFeature& operator=(const GraphicsFeature&) = delete;
		GraphicsFeature& operator=(GraphicsFeature&&) = delete;

		void Set(T&& NewValue)
		{
			Value = NewValue;
		}

		void Reset()
		{
			Value = std::nullopt;
		}

	private:
		const std::string FeatureName;
		std::optional<Type> Value;
	};

	class EARENDIL_API GraphicsDeviceFeatures final
	{
	public:
		void Reset();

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
	};

	// TODO : look at this https://d3d12infodb.boolka.dev/
}

#endif // EARENDIL_CORE_GRAPHICS_GRAPHICS_DEVICE_FEATURE_H