#pragma once

#ifndef EARENDIL_PLUGINS_AMD_H
#define EARENDIL_PLUGINS_AMD_H

#include <plugin/IPlugin.h>

#include <common/IncludeBeforeWindowsHeaders.h>

#include <memory> // std::unique_ptr

#include <windows.h> // For amd_ags.h

#include <amd_ags.h> // AGSContext, AGSGPUInfo

namespace Earendil::Graphics
{
	class AMDGraphicsDriverService;
	class AMDGraphicsProfilingService;
}


class AMD final : public Earendil::Plugin::IPlugin
{
public:
	// Needs to be defined in .cpp where the definitions of AMDGraphicsDriverService and AMDGraphicsProfilingService is available for std::unique_ptr default deleter
	virtual ~AMD() noexcept override;

	virtual void OnLoad() noexcept override;

	virtual void OnUnload() noexcept override;

private:
	::AGSContext *AGSContext{ nullptr };
	::AGSGPUInfo GPUInfo{};
	std::unique_ptr<Earendil::Graphics::AMDGraphicsDriverService> DriverService{};
	std::unique_ptr<Earendil::Graphics::AMDGraphicsProfilingService> ProfilingService{};
};

#endif // EARENDIL_PLUGINS_AMD_H