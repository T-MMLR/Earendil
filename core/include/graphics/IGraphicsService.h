#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_GRAPHICS_SERVICE_H
#define EARENDIL_CORE_GRAPHICS_GRAPHICS_SERVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <service/Service.h>
#include <graphics/IGraphicsDevice.h> // IGraphicsDevice
#include <graphics/ResourceFormat.h> // ResourceFormatInfo, ResourceFormat
#include <app/IPlatformApplication.h> // WindowHandle
#include <common/Utils.h> // STRINGIFY

#include <iostream> // std::cout
#include <memory> // std::shared_ptr
#include <cstddef> // std::size_t
#include <array> // std::array

namespace Earendil::Graphics
{
	class IGraphicsService
	{
	public:
		EARENDIL_API IGraphicsService();
		virtual ~IGraphicsService() = default;

		/**
		 * @brief Each derived class should return the unique API name of the underlying implementation (e.g. D3D12, D3D11, Vulkan).
		 * @return A string view of the API name of this implementation.
		 */
		[[nodiscard]] virtual const std::string_view GetAPIName() const = 0;

		/**
		 * @brief This is run once by the application loop to set some common settings variables.
		 * This should be a lightweight method, and avoid to create heavy state (this should be done in Initialize).
		 * @param DebugEnabled Whether to enable debug features.
		 */
		virtual void Setup(bool DebugEnabled) = 0;
		/**
		 * @brief This is called by the application loop after the call to Setup, once per application.
		 */
		virtual void Initialize() = 0;
		virtual void Deinitialize() = 0;
		virtual void BeforeRenderFrame() = 0;
		
		[[nodiscard]] virtual std::shared_ptr<IGraphicsDevice> GetGraphicsDeviceByIndex(std::size_t Index) const = 0;
		[[nodiscard]] virtual std::shared_ptr<IGraphicsDevice> GetSoftwareGraphicsDevice() const = 0;
		[[nodiscard]] virtual std::size_t GetGraphicsDevicesCount() const = 0;
		/**
		 * @brief nullptr is allowed, in which case the implementation is free to select any IGraphicsDevice instance 
		 * exposed in GetGraphicsDeviceByIndex.
		 * @param GraphicsDevice 
		 */
		virtual void SetPreferredGraphicsDevice(std::shared_ptr<Earendil::Graphics::IGraphicsDevice> GraphicsDevice) = 0;
		[[nodiscard]] virtual Earendil::App::WindowHandle GetWindow() const = 0;
		[[nodiscard]] virtual bool SetWindow(Earendil::App::WindowHandle Window) = 0;
		[[nodiscard]] virtual bool IsDebugEnabled() const = 0;
		[[nodiscard]] virtual bool SupportsRuntimeDeviceRemoval() const = 0;
		/**
		 * @brief Whether the graphics service supports displays with VRR (VSync off) and tearing.
		 * @return Tearing/VRR support.
		 */
		[[nodiscard]] virtual bool SupportsVariableRefreshRateTearingDisplay() const = 0;
		[[nodiscard]] EARENDIL_API const Earendil::Graphics::ResourceFormatInfo& GetFormatInfo(Earendil::Graphics::ResourceFormat Format) const;


		[[nodiscard]] static inline constexpr const std::string_view GetServiceUniqueName()
		{
			return "GRAPHICS_SERVICE";
		}

	protected:
		EARENDIL_API void SetFormatSupport(Earendil::Graphics::ResourceFormat Format, Earendil::Graphics::ResourceFormatInfo::SupportInfo SupportInfo);

	private:
		std::array<ResourceFormatInfo, static_cast<std::size_t>(ResourceFormat::NUM)> ResourceFormats;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_GRAPHICS_SERVICE_H
