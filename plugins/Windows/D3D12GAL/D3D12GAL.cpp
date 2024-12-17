#include "D3D12GAL.h"

EARENDIL_PLUGIN(D3D12GAL)

inline void D3D12GAL::OnLoad()
{
	Earendil::Service::ServiceRegistry& Registry = Earendil::Service::ServiceRegistry::GetInstance();
	const std::shared_ptr<Earendil::Service::Service<Earendil::Graphics::IGraphicsService>> Service = Registry.GetService<Earendil::Graphics::IGraphicsService>();
	if (Service)
	{
		ASSERT_EQUAL(ServiceInstance, nullptr);
		ServiceInstance = new Earendil::D3D12GAL::D3D12GALService;
		Service->RegisterImplementation(ServiceInstance);
	}
	else
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get IGraphicsService instance : the service registry contains nullptr, it hasn't been initialized yet. Skipping plugin OnLoad.");
	}
}

inline void D3D12GAL::OnUnload()
{
	Earendil::Service::ServiceRegistry& Registry = Earendil::Service::ServiceRegistry::GetInstance();
	const std::shared_ptr<Earendil::Service::Service<Earendil::Graphics::IGraphicsService>> Service = Registry.GetService<Earendil::Graphics::IGraphicsService>();
	if (Service)
	{
		ASSERT_N_EQUAL(ServiceInstance, nullptr);
		Service->UnregisterImplementation(ServiceInstance);
		delete ServiceInstance;
		ServiceInstance = nullptr;
	}
	else
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get IGraphicsService instance : the service registry contains nullptr, it hasn't been initialized yet. Skipping plugin OnUnload.");
	}
}
