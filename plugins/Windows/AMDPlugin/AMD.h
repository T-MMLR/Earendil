#pragma once

#ifndef EARENDIL_PLUGINS_AMD_H
#define EARENDIL_PLUGINS_AMD_H

#include <plugin/IPlugin.h>

#include <common/IncludeBeforeWindowsHeaders.h>

#include <windows.h> // For amd_ags.h

#include <amd_ags.h> // AGSContext, AGSGPUInfo


class AMD final : public Earendil::Plugin::IPlugin
{
public:
	~AMD() override = default;

	virtual void OnLoad() noexcept override;

	virtual void OnUnload() noexcept override;

private:
	::AGSContext *AGSContext{ nullptr };
	::AGSGPUInfo GPUInfo{};

public:
	static constexpr inline const char *const AMD_LOGGER{ "LogAMD" };
};

#endif // EARENDIL_PLUGINS_AMD_H