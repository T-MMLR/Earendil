#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_GRAPHICS_DEVICE_FEATURE_H
#define EARENDIL_CORE_GRAPHICS_GRAPHICS_DEVICE_FEATURE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <memory> // std::shared_ptr
#include <string> // std::string
#include <cstddef> // std::size_t

namespace Earendil::Graphics
{
	template<typename T>
	class GraphicsDeviceFeature final
	{
	public:
		using Type = T;


	private:
		std::string FeatureName;

	};

	template<typename T>
	class GraphicsDeviceCapability
	{
	private:
		const GraphicsDeviceFeature<T>& FeatureType;
		T Value;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_GRAPHICS_DEVICE_FEATURE_H