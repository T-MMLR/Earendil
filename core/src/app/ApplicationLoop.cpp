#include <app/ApplicationLoop.h>

#include <app/INativeApplication.h> // INativeApplication
#include <service/ServiceRegistry.h> // ServiceRegistry
#include <common/Asserts.h> // ASSERT_EQUAL, ASSERT_N_EQUAL
#include<common/Logger.h>

Earendil::App::ApplicationLoop::ApplicationLoop(INativeApplication &OwningApplication) : PlatformApp{OwningApplication}, GraphicsService{ nullptr }
{
}

EARENDIL_API void Earendil::App::ApplicationLoop::OnApplicationLoopInitialize()
{
	// TODO : find project

	// TODO : assert GraphicsSevice == nullptr
	ASSERT_EQUAL(GraphicsService, nullptr);

	GraphicsService = std::make_shared<Earendil::Service::Service<Earendil::Graphics::IGraphicsService>>();
	Earendil::Service::ServiceRegistry::GetInstance().RegisterService<Earendil::Graphics::IGraphicsService>(GraphicsService);

	PlatformApp.GetPluginManager().DiscoverAllPlugins();

	if (GraphicsService->GetImplementationsCount() == 0)
	{
		// TODO : log error no GAL found
		Earendil::Logger::GetLoggerInstance(EARENDIL_LOGGER)->error("No IGraphicsService implementation found. Aborting application.");
		PlatformApp.RequestTermination(EXIT_FAILURE);
		return;
	}

	Earendil::Graphics::IGraphicsService& GAL{ GraphicsService->GetImplementation() };

	Earendil::Logger::GetLoggerInstance(EARENDIL_LOGGER)->info("Chosen graphics API : {}.", GAL.GetAPIName());

	GAL.Initialize(true);
}

EARENDIL_API void Earendil::App::ApplicationLoop::OnBeforeRenderFrame()
{
	ASSERT_N_EQUAL(GraphicsService, nullptr);

	GraphicsService->GetImplementation().BeforeRenderFrame();
	
}

EARENDIL_API void Earendil::App::ApplicationLoop::OnApplicationLoopDeinitialize()
{
	ASSERT_N_EQUAL(GraphicsService, nullptr);

	GraphicsService->GetImplementation().Deinitialize();
}
