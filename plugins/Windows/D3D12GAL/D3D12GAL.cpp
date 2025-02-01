#include "D3D12GAL.h"

#include <common/Logger.h> // LOG_DEBUG

EARENDIL_PLUGIN(D3D12GAL)

inline void D3D12GAL::OnLoad()
{
	LOG_DEBUG(::D3D12GAL::D3D12GAL_LOGGER, "OnLoad called");
	Earendil::Service::ServiceRegistry& Registry = Earendil::Service::ServiceRegistry::GetInstance();
	ASSERT_EQUAL(ServiceInstance, nullptr);
	ServiceInstance = new Earendil::D3D12GAL::D3D12GALService;
	Registry.RegisterImplementation<Earendil::Graphics::IGraphicsService>(ServiceInstance);
}

inline void D3D12GAL::OnUnload()
{
	LOG_DEBUG(::D3D12GAL::D3D12GAL_LOGGER, "OnUnload called");
	Earendil::Service::ServiceRegistry& Registry = Earendil::Service::ServiceRegistry::GetInstance();
	
	ASSERT_N_EQUAL(ServiceInstance, nullptr);
	Registry.UnregisterImplementation<Earendil::Graphics::IGraphicsService>(ServiceInstance);
	delete ServiceInstance;
	ServiceInstance = nullptr;
}
