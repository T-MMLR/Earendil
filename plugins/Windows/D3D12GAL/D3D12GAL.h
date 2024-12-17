#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_H
#define EARENDIL_PLUGINS_D3D12_GAL_H

#include <plugin/IPlugin.h>
#include <service/ServiceRegistry.h> // ServiceRegistry
#include <graphics/IGraphicsService.h> // IGraphicsService
#include <common/Asserts.h> // ASSERT_EQUAL, ASSERT_N_EQUAL

#include "D3D12GALService.h" // D3D12GALService

class D3D12GAL final : public Earendil::Plugin::IPlugin
{
public:
	~D3D12GAL() override
	{
	}

	virtual void OnLoad() override;

	virtual void OnUnload() override;

public:
	static inline const char *const D3D12GAL_LOGGER{ "LogD3D12" };

private:
	Earendil::D3D12GAL::D3D12GALService *ServiceInstance{ nullptr };
};

#endif // EARENDIL_PLUGINS_D3D12_GAL_H