#include "D3D12GAL.h"

#include "D3D12GALService.h" // D3D12GALService
#include "DXGI/DXGIVersion.h" // DXGI_MAX_VERSION
#include <service/ServiceRegistry.h> // ServiceRegistry
#include <graphics/IGraphicsService.h> // IGraphicsService
#include <common/Asserts.h> // ASSERT_EQUAL, ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_INFO

#include <new> // std::nothrow

EARENDIL_PLUGIN_IMPLEMENTATION(D3D12GAL)

void D3D12GAL::OnLoad() noexcept
{
	LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "OnLoad called. Registering GAL service. Compiled DXGI version : 1.{}.", DXGI_MAX_VERSION);

	ASSERT_EQUAL(LifetimeToken, nullptr);
	LifetimeToken = Earendil::Service::LifetimeToken::Create("Plugin/D3D12GAL");

	Earendil::Service::ServiceRegistry& Registry{ Earendil::Service::ServiceRegistry::GetInstance() };
	ASSERT_EQUAL(ServiceInstance, nullptr);
	ServiceInstance = std::make_unique<Earendil::D3D12GAL::D3D12GALService>();
	ASSERT_N_EQUAL(ServiceInstance, nullptr);
}

void D3D12GAL::OnUnload() noexcept
{
	LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "OnUnload called. Unregistering GAL service.");
	Earendil::Service::ServiceRegistry& Registry{ Earendil::Service::ServiceRegistry::GetInstance() };
	
	ASSERT_N_EQUAL(ServiceInstance, nullptr);
	ServiceInstance.reset();
}
