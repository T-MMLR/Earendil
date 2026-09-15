#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_GRAPHICS_PROFILER_H
#define EARENDIL_CORE_GRAPHICS_GRAPHICS_PROFILER_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/EarendilExport.h> // EARENDIL_API
#include <common/CommonMacros.h> // CONCAT

#include <string> // std::string

#if defined(EARENDIL_DEBUG)
#include <format> // std::format
#endif

namespace Earendil::Graphics
{
	/**
	 * @brief See : https://developer.nvidia.com/blog/best-practices-gpu-performance-events/
	 */
	class EARENDIL_API GraphicsProfiler final
	{
	public:
		GraphicsProfiler() = delete;

		static void Initialize();
		static void Deinitialize();

		static void BeginCPUEvent(const std::string& EventName);
		static void EndCPUEvent(const std::string& EventName);
		static void BeginGPUEvent(void *Context, const std::string& EventName);
		static void EndGPUEvent(void *Context, const std::string& EventName);

		/**
		 *
		 * Windows Pix : PIXSetMarker
		 */
		static void SetCPUMarker(const std::string& MarkerName);
		static void SetGPUMarker(void *Context, const std::string& MarkerName);

		/**
		 *
		 * Windows Pix : PIXReportCounter
		 */
		static void SetStatValue(const std::string& StatName, float Value);


		static void SetEnabled(bool NewEnabled);
		[[nodiscard]] static bool IsEnabled() { return Enabled; } // Implicitely inline because class member and in header
		[[nodiscard]] static bool IsAnyProfilerAvailable();
	private:
		static bool Enabled;
	};

	class EARENDIL_API ScopedGraphicsCPUEvent final
	{
	public:
		explicit ScopedGraphicsCPUEvent(const std::string& ScopedEventName);
		~ScopedGraphicsCPUEvent();

	private:
		std::string EventName;
	};

#if defined(EARENDIL_DEBUG)
#define SCOPED_GRAPHICS_CPU_EVENT(Name) Earendil::Graphics::ScopedGraphicsCPUEvent CONCAT(GENERATED_ScopedGraphicsCPUEvent, __LINE__){ std::format("[{}] {}", __FUNCTION__, Name) }
#else
#define SCOPED_GRAPHICS_CPU_EVENT(Name) Earendil::Graphics::ScopedGraphicsCPUEvent CONCAT(GENERATED_ScopedGraphicsCPUEvent, __LINE__){ Name }
#endif

	class EARENDIL_API ScopedGraphicsGPUEvent final
	{
	public:
		explicit ScopedGraphicsGPUEvent(void *Context, const std::string& ScopedEventName);
		~ScopedGraphicsGPUEvent();

	private:
		std::string EventName;
		void *GPUContext;
	};

#if defined(EARENDIL_DEBUG)
#define SCOPED_GRAPHICS_GPU_EVENT(Name) Earendil::Graphics::ScopedGraphicsGPUEvent CONCAT(GENERATED_ScopedGraphicsGPUEvent, __LINE__){ std::format("[{}] {}", __FUNCTION__, Name) }
#else
#define SCOPED_GRAPHICS_GPU_EVENT(Name) Earendil::Graphics::ScopedGraphicsGPUEvent CONCAT(GENERATED_ScopedGraphicsGPUEvent, __LINE__){ Name }
#endif
}

#endif // EARENDIL_CORE_GRAPHICS_GRAPHICS_PROFILER_H