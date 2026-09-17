#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_SERVICE_H
#define EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_SERVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Result.h> // Result, EmptyResult
#include <service/Service.h>

#include <memory> // std::unique_ptr
#include <string> // std::string

namespace Earendil::Graphis
{
	class IGraphicsDevice;
	class IGraphicsLogicalDevice;

	class IGraphicsDeviceService
	{
	public:
		inline bool IsContextCompatible() const { return true; };

		// Device creation

		virtual bool HasCustomLogicalDeviceCreation() const = 0;
		virtual Earendil::Result<std::unique_ptr<IGraphicsLogicalDevice>, std::string> CreateLogicalDevice(IGraphicsDevice& Device, bool DebugEnabled) const = 0;
		virtual Earendil::EmptyResult<std::string> DestroyLogicalDevice(IGraphicsLogicalDevice& LogicalDevice) const = 0;
		// TODO : check that HasCustomLogicalDeviceCreation
		virtual bool IsLogicalDeviceCreatedByThis(IGraphicsLogicalDevice& LogicalDevice) const = 0;

		// TODO : add device info query

	public:
		static inline constexpr const char* ServiceUniqueName{ "GRAPHICS_DEVICE_SERVICE" };
	};
}

#endif // EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_SERVICE_H