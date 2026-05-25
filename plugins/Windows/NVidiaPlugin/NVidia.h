#pragma once

#ifndef EARENDIL_PLUGINS_NVIDIA_H
#define EARENDIL_PLUGINS_NVIDIA_H

#include <plugin/IPlugin.h>

#include <memory> // std::shared_ptr

namespace Earendil::Graphics
{
	class NVidiaDisplayManagementService;
}


class NVidia final : public Earendil::Plugin::IPlugin
{
public:
	~NVidia() override = default;

	virtual void OnLoad() noexcept override;

	virtual void OnUnload() noexcept override;

private:
	std::shared_ptr<Earendil::Graphics::NVidiaDisplayManagementService> ServiceInstance{ nullptr };

public:
	static constexpr inline const char* const NVIDIA_LOGGER{ "LogNVidia" };
};

#endif // EARENDIL_PLUGINS_NVIDIA_H