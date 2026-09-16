#pragma once

#ifndef EARENDIL_PLUGINS_AMD_AMD_GRAPHICS_PROFILING_SERVICE_H
#define EARENDIL_PLUGINS_AMD_AMD_GRAPHICS_PROFILING_SERVICE_H

#include <graphics/IGraphicsProfilingService.h>
#include <service/SelfRegisteringService.h> // SelfRegisteringService

#include <common/IncludeBeforeWindowsHeaders.h>

#include <string> // std::string

#include <windows.h> // For amd_ags.h

#include <amd_ags.h> // AGSContext

namespace Earendil::Graphics
{
	class AMDGraphicsProfilingService final : public Earendil::Service::SelfRegisteringService<IGraphicsProfilingService>
	{
	public:
		explicit AMDGraphicsProfilingService(::AGSContext *Context);

		void Initialize() override;
		void Deinitialize() override;
		void BeginCPUEvent(const std::string& EventName) override;
		void EndCPUEvent(const std::string& EventName) override;
		void BeginGPUEvent(ICommandList& CommandList, const std::string& EventName) override;
		void EndGPUEvent(ICommandList& CommandList, const std::string& EventName) override;
		void SetCPUMarker(const std::string& MarkerName) override;
		void SetGPUMarker(ICommandList& CommandList, const std::string& MarkerName) override;
		const std::string &GetToolName() const override;
		void SetStatValue(const std::string &StatName, float Value) override;

	private:
		static const inline std::string RGP_NAME{ "AMD Radeon GPU Profiler (RGP)" };

		::AGSContext *Context{ nullptr };
	};
}

#endif // EARENDIL_PLUGINS_AMD_AMD_GRAPHICS_PROFILING_SERVICE_H