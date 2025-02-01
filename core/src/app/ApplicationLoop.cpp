#include <app/ApplicationLoop.h>

#include <app/IPlatformApplication.h> // IPlatformApplication
#include <service/ServiceRegistry.h> // ServiceRegistry
#include <common/Asserts.h> // ASSERT_EQUAL, ASSERT_N_EQUAL
#include<common/Logger.h>

Earendil::App::ApplicationLoop::ApplicationLoop(IPlatformApplication &OwningApplication) : PlatformApp{OwningApplication}, GraphicsService{ nullptr }
{
}

EARENDIL_API void Earendil::App::ApplicationLoop::OnApplicationLoopInitialize()
{
	// TODO : since this should only be called once, maybe add a DEBUG only check, with a local static variable, to ensure that the method is not executed several times

	// TODO : find project

	ASSERT_EQUAL(GraphicsService, nullptr);

	GraphicsService = Earendil::Service::ServiceRegistry::GetInstance().GetOrCreateService<Earendil::Graphics::IGraphicsService>();

	ASSERT_N_EQUAL(GraphicsService, nullptr);

	PlatformApp.GetPluginManager().DiscoverAllPlugins();

	if (Earendil::Service::ServiceRegistry::GetInstance().GetImplementationsCount<Earendil::Graphics::IGraphicsService>() == 0)
	{
		LOG_ERROR_BREAK(EARENDIL_LOGGER, "No IGraphicsService implementation plugin found. Aborting application.");
		PlatformApp.RequestTermination(EXIT_FAILURE);
		return;
	}

	Earendil::Graphics::IGraphicsService *GAL{ Earendil::Service::ServiceRegistry::GetInstance().GetPreferredImplementation<Earendil::Graphics::IGraphicsService>() };

	if (GAL)
	{
		Earendil::Logger::GetLoggerInstance(EARENDIL_LOGGER)->info("Chosen graphics API : {}.", GAL->GetAPIName());

		GAL->Initialize(true);
	}
	// TODO : log error
}

EARENDIL_API void Earendil::App::ApplicationLoop::OnBeforeRenderFrame()
{
	ASSERT_N_EQUAL(GraphicsService, nullptr);

	Earendil::Graphics::IGraphicsService *GAL{ Earendil::Service::ServiceRegistry::GetInstance().GetPreferredImplementation<Earendil::Graphics::IGraphicsService>() };

	if (GAL)
	{
		GAL->BeforeRenderFrame();
	}
	
}

EARENDIL_API void Earendil::App::ApplicationLoop::OnApplicationLoopDeinitialize()
{
	ASSERT_N_EQUAL(GraphicsService, nullptr);

	Earendil::Graphics::IGraphicsService *GAL{ Earendil::Service::ServiceRegistry::GetInstance().GetPreferredImplementation<Earendil::Graphics::IGraphicsService>() };

	if (GAL)
	{
		GAL->Deinitialize();
	}
}
