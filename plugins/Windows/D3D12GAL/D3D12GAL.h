#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_H
#define EARENDIL_PLUGINS_D3D12_GAL_H

#include <plugin/IPlugin.h>

#include <service/LifetimeToken.h> // LifetimeToken

#include <memory> // std::unique_ptr

namespace Earendil::D3D12GAL
{
	class D3D12GALService;
}


class D3D12GAL final : public Earendil::Plugin::IPlugin
{
public:
	~D3D12GAL() override = default;
	
	virtual void OnLoad() noexcept override;

	virtual void OnUnload() noexcept override;

public:
	static constexpr inline const char *const D3D12GAL_LOGGER{ "LogD3D12" };

private:
	std::unique_ptr<Earendil::D3D12GAL::D3D12GALService> ServiceInstance{};
	std::shared_ptr<Earendil::Service::LifetimeToken> LifetimeToken{ nullptr };
};

#endif // EARENDIL_PLUGINS_D3D12_GAL_H