#pragma once

#ifndef EARENDIL_PLUGINS_WIN_PIX_GRAPHICS_PROFILING_SERVICE_H
#define EARENDIL_PLUGINS_WIN_PIX_GRAPHICS_PROFILING_SERVICE_H

#include <graphics/IGraphicsProfilingService.h>

#include <service/SelfRegisteringService.h> // SelfRegisteringService

namespace Earendil::Graphics
{
	class WinPixGraphicsProfilingService final : public Service::SelfRegisteringService<IGraphicsProfilingService>
	{
	public:
		// Inherited via IGraphicsProfilingService
		void Initialize() override;
		void Deinitialize() override;
		void BeginCPUEvent(void *Context, const std::string& EventName) override;
		void EndCPUEvent(void *Context, const std::string& EventName) override;
		void BeginGPUEvent(void *Context, const std::string& EventName) override;
		void EndGPUEvent(void *Context, const std::string& EventName) override;
		void SetCPUMarker(void *Context, const std::string& MarkerName) override;
		void SetGPUMarker(void *Context, const std::string& MarkerName) override;
		const std::string& GetToolName() const override;
		// It is recommended that values be in [0 ; 100]
		void SetStatValue(const std::string& StatName, float Value) override;
		
	private:
		static const inline std::string PIX_NAME{ "Windows Pix" };
	};
}

#endif // EARENDIL_PLUGINS_WIN_PIX_GRAPHICS_PROFILING_SERVICE_H