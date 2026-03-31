#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_GRAPHICS_PROFILER_H
#define EARENDIL_CORE_GRAPHICS_GRAPHICS_PROFILER_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <string> // std::string

namespace Earendil::Graphics
{
	class EARENDIL_API GraphicsProfiler final
	{
	public:
		GraphicsProfiler() = delete;

		static void Initialize();
		static void Deinitialize();

		static void BeginCPUEvent(const std::string& EventName);
		static void EndCPUEvent(const std::string& EventName);
		static void BeginGPUEvent(const std::string& EventName);
		static void EndGPUEvent(const std::string& EventName);

		/**
		 *
		 * Windows Pix : PIXSetMarker
		 */
		static void SetCPUMarker(const std::string& MarkerName);
		// TODO : add command list
		static void SetGPUMarker(const std::string& MarkerName);

		/**
		 *
		 * Windows Pix : PIXReportCounter
		 */
		static void SetStatValue(const std::string& StatName, float Value);


		static void SetEnabled(bool NewEnabled);
	private:
		static bool Enabled;
	};

	class EARENDIL_API ScopedGraphicsCPUEvent final
	{
	public:
		explicit ScopedGraphicsCPUEvent(const std::string& EventName);
		~ScopedGraphicsCPUEvent();

	private:
		std::string EventName;
	};

	class EARENDIL_API ScopedGraphicsGPUEvent final
	{
	public:
		explicit ScopedGraphicsGPUEvent(const std::string& EventName);
		~ScopedGraphicsGPUEvent();

	private:
		std::string EventName;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_GRAPHICS_PROFILER_H