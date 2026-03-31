#include "WinPix.h"

// #include "WinPixProfilingService.h" // WinPixProfilingService
#include <service/ServiceRegistry.h> // ServiceRegistry
#include <graphics/IGraphicsProfilingService.h> // IGraphicsProfilingService
#include <common/Asserts.h> // ASSERT_EQUAL, ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_INFO
#include "WinPixGraphicsProfilingService.h" // WinPixGraphicsProfilingService

EARENDIL_PLUGIN(WinPix)

void WinPix::OnLoad()
{
	LOG_INFO(::WinPix::WIN_PIX_LOGGER, "OnLoad called. Registering WinPix graphics profiling service.");
	Earendil::Service::ServiceRegistry& Registry{ Earendil::Service::ServiceRegistry::GetInstance() };

	ASSERT_EQUAL(ServiceInstance, nullptr);
	ServiceInstance = new Earendil::Graphics::WinPixGraphicsProfilingService;
	Registry.RegisterImplementation<Earendil::Graphics::IGraphicsProfilingService>(ServiceInstance, this);
}

void WinPix::OnUnload()
{
	LOG_INFO(::WinPix::WIN_PIX_LOGGER, "OnUnload called. Unregistering WinPix graphics profiling service.");
	Earendil::Service::ServiceRegistry& Registry{ Earendil::Service::ServiceRegistry::GetInstance() };

	ASSERT_N_EQUAL(ServiceInstance, nullptr);
	Registry.UnregisterImplementation<Earendil::Graphics::IGraphicsProfilingService>(ServiceInstance);
	delete ServiceInstance;
	ServiceInstance = nullptr;
}
