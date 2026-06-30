#pragma once

#ifndef EARENDIL_PLUGINS_INTEL_H
#define EARENDIL_PLUGINS_INTEL_H

#include <plugin/IPlugin.h>

#include <memory> // std::shared_ptr

#include <igcl_api.h> // igcl_api_handle_t


class Intel final : public Earendil::Plugin::IPlugin
{
public:
	~Intel() override = default;

	virtual void OnLoad() noexcept override;

	virtual void OnUnload() noexcept override;

private:
	::ctl_api_handle_t IGCLAPIHandle{ nullptr };

public:
	static constexpr inline const char* const INTEL_LOGGER{ "LogIntel" };
};

#endif // EARENDIL_PLUGINS_INTEL_H