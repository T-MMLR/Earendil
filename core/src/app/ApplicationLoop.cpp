#include <app/ApplicationLoop.h>

#include <app/IApplication.h> // IApplication
#include <service/ServiceRegistry.h> // ServiceRegistry

Earendil::App::ApplicationLoop::ApplicationLoop(IApplication &OwningApplication) : PlatformApp{OwningApplication}, GraphicsService{ nullptr }
{
}

EARENDIL_API void Earendil::App::ApplicationLoop::OnApplicationLoopInitialize()
{
	// TODO : find project

	// TODO : assert GraphicsSevice == nullptr
	GraphicsService = std::make_shared<Earendil::Service::Service<Earendil::Graphics::IGraphicsService>>();
	Earendil::Service::ServiceRegistry::GetInstance().RegisterService<Earendil::Graphics::IGraphicsService>(GraphicsService);

	PlatformApp.GetPluginManager().DiscoverAllPlugins();

	// GraphicsService->GetImplementation();
}
