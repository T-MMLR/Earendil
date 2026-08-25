#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_GRAPHICS_PROFILING_SERVICE_H
#define EARENDIL_CORE_GRAPHICS_GRAPHICS_PROFILING_SERVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <service/Service.h>

#include <string> // std::string

namespace Earendil::Graphics
{
	class IGraphicsProfilingService
	{
	public:
		EARENDIL_API IGraphicsProfilingService() = default;
		virtual ~IGraphicsProfilingService() = default;

		[[nodiscard]] inline bool IsContextCompatible() const { return true; };

		virtual void Initialize() = 0;
		virtual void Deinitialize() = 0;

		virtual void BeginCPUEvent(const std::string& EventName) = 0;
		virtual void EndCPUEvent(const std::string& EventName) = 0;
		virtual void BeginGPUEvent(const std::string& EventName) = 0;
		virtual void EndGPUEvent(const std::string& EventName) = 0;

		/**
		 *
		 * Windows Pix : PIXSetMarker
		 */
		virtual void SetCPUMarker(const std::string& MarkerName) = 0;
		// TODO : add command list
		virtual void SetGPUMarker(const std::string& MarkerName) = 0;

		virtual const std::string& GetToolName() const = 0;

		/**
		 *
		 * Windows Pix : PIXReportCounter 
		 */
		virtual void SetStatValue(const std::string& StatName, float Value) = 0;


		[[nodiscard]] static inline constexpr const std::string_view GetServiceUniqueName()
		{
			return "GRAPHICS_PROFILING_SERVICE";
		}
	};

	static_assert(Earendil::Service::ServiceInterface<IGraphicsProfilingService>);
}

#endif // EARENDIL_CORE_GRAPHICS_GRAPHICS_PROFILING_SERVICE_H