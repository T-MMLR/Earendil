#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_GRAPHICS_SERVICE_H
#define EARENDIL_CORE_GRAPHICS_GRAPHICS_SERVICE_H

#include <service/Service.h>
#include <graphics/IGraphicsDevice.h> // IGraphicsDevice
#include <app/INativeApplication.h> // WindowHandle

#include <iostream> // std::cout
#include <memory> // std::shared_ptr
#include <cstddef> // std::size_t

namespace Earendil::Graphics
{
	class IGraphicsService
	{
	public:
		virtual ~IGraphicsService() = default;

		/**
		 * @brief Each derived class should return the unique API name of the underlying implementation (e.g. D3D12, D3D11, Vulkan).
		 * @return A string view of the API name of this implementation.
		 */
		[[nodiscard]] virtual const std::string_view GetAPIName() const = 0;

		virtual void Initialize(bool DebugEnabled) = 0;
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
	};

	constexpr static inline const char *const GRAPHICS_SERVICE_NAME{"GRAPHICS_SERVICE"};
}

template<>
inline Earendil::Graphics::IGraphicsService& Earendil::Service::Service<Earendil::Graphics::IGraphicsService>::GetImplementation()
{
	return this->GetImplementationByIndex(0);
}

template<>
inline const std::string_view Earendil::Service::Service<Earendil::Graphics::IGraphicsService>::GetServiceUniqueName()
{
	return Earendil::Graphics::GRAPHICS_SERVICE_NAME;
}

template<>
inline void Earendil::Service::Service<Earendil::Graphics::IGraphicsService>::OnImplementationRegistered(Earendil::Graphics::IGraphicsService *NewImplementation) const
{
	std::cout << "Registered new graphics implementation : " << NewImplementation->GetAPIName() << "\n";
}

template<>
inline void Earendil::Service::Service<Earendil::Graphics::IGraphicsService>::OnImplementationUnregistered(Earendil::Graphics::IGraphicsService *Implementation) const
{
	std::cout << "Unregistered graphics implementation : " << Implementation->GetAPIName() << "\n";
}

#endif // EARENDIL_CORE_GRAPHICS_GRAPHICS_SERVICE_H
