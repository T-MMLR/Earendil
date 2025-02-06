#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_GRAPHICS_DEVICE_FEATURE_H
#define EARENDIL_CORE_GRAPHICS_GRAPHICS_DEVICE_FEATURE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <memory> // std::shared_ptr
#include <string> // std::string
#include <cstddef> // std::size_t
#include <optional> // std::optional, std::nullopt

namespace Earendil::Graphics
{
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
		GraphicsFeature<std::size_t> ShaderModel{ "dzdz" };
	};

	// TODO : look at this https://d3d12infodb.boolka.dev/
}

#endif // EARENDIL_CORE_GRAPHICS_GRAPHICS_DEVICE_FEATURE_H