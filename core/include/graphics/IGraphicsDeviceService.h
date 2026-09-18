#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_SERVICE_H
#define EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_SERVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Result.h> // Result, EmptyResult
#include <service/Service.h>
#include <graphics/IGraphicsDevice.h> // IGraphicsDevice, GraphicsDeviceType

#include <memory> // std::unique_ptr
#include <string> // std::string
#include <optional> // std::optional

namespace Earendil::Graphics
{
	class IGraphicsDevice;
	class IGraphicsLogicalDevice;

	class IGraphicsDeviceService
	{
	public:
		inline bool IsContextCompatible() const { return true; };

		// Device creation

		virtual bool HasLogicalDeviceCreationOverride() const = 0;
		virtual Earendil::Result<std::unique_ptr<IGraphicsLogicalDevice>, std::string> CreateNativeLogicalDevice(IGraphicsDevice& Device, bool DebugEnabled) const = 0;
		virtual Earendil::EmptyResult<std::string> DestroyLogicalDevice(IGraphicsLogicalDevice& LogicalDevice) const = 0;

		EARENDIL_API bool IsLogicalDeviceCreatedByThis(IGraphicsLogicalDevice& LogicalDevice) const
		{
			if (!HasLogicalDeviceCreationOverride())
			{
				return false;
			}

			return IsLogicalDeviceCreatedByThis(LogicalDevice);
		}

		inline virtual std::optional<GraphicsDeviceType> GetGraphicsDeviceType(IGraphicsDevice& Device) const { return std::nullopt; };

	private:
		inline virtual bool IsLogicalDeviceCreatedByThis(IGraphicsLogicalDevice& LogicalDevic) const { return false; }

	public:
		static inline constexpr const char* ServiceUniqueName{ "GRAPHICS_DEVICE_SERVICE" };
	};
}

#endif // EARENDIL_CORE_GRAPHICS_IGRAPHICS_DEVICE_SERVICE_H