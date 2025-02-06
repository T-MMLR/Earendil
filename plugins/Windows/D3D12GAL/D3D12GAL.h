#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_H
#define EARENDIL_PLUGINS_D3D12_GAL_H

#include <plugin/IPlugin.h>

#include "D3D12GALService.h" // D3D12GALService

class Earendil::D3D12GAL::D3D12GALService;

class D3D12GAL final : public Earendil::Plugin::IPlugin
{
public:
	~D3D12GAL() override
	{
	}

	virtual void OnLoad() override;

	virtual void OnUnload() override;

public:
	static constexpr const char *const D3D12GAL_LOGGER{ "LogD3D12" };

private:
	Earendil::D3D12GAL::D3D12GALService *ServiceInstance{ nullptr };
};

#endif // EARENDIL_PLUGINS_D3D12_GAL_H