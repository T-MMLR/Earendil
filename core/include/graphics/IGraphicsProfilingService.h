#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_GRAPHICS_PROFILING_SERVICE_H
#define EARENDIL_CORE_GRAPHICS_GRAPHICS_PROFILING_SERVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <service/Service.h>

#include <string> // std::string

namespace Earendil::Graphics
{
	class ICommandList;

	/**
	 * @brief See : https://developer.nvidia.com/blog/best-practices-gpu-performance-events/
	 * See : https://gpuopen.com/manuals/rgp_manual/user_debug_markers/
	 * See : https://microsoft.github.io/DirectX-Specs/d3d/D3D12PIXMarkers.html
	 */
	class IGraphicsProfilingService
	{
	public:
		EARENDIL_API IGraphicsProfilingService() = default;
		virtual ~IGraphicsProfilingService() = default;

		[[nodiscard]] inline bool IsContextCompatible() const { return true; };

		virtual void Initialize() = 0;
		virtual void Deinitialize() = 0;

		/**
		 * @brief Always call matching EndCPUEvent. Avoid calling Begin and End in different threads or different command lists that target different execution lanes (queues).
		 * Prefer static names to dynamically formatted event names, as it helps profiling tools match events through different frames.
		 * @param EventName The event name.
		 * 
		 * D3D: PIXBeginEvent
		 */
		virtual void BeginCPUEvent(const std::string& EventName) = 0;
		/**
		 * @brief Always call after a matching BeginCPUEvent. Avoid calling Begin and End in different threads or different command lists that target different execution lanes (queues).
		 * Prefer static names to dynamically formatted event names, as it helps profiling tools match events through different frames.
		 * @param EventName The event name, must be the same as the name used during the call to BeginCPUEvent.
		 *
		 * D3D: PIXEndEvent
		 */
		virtual void EndCPUEvent(const std::string& EventName) = 0;
		/**
		 * @brief Always call matching EndGPUEvent. Avoid calling Begin and End in different threads or different command lists that target different execution lanes (queues).
		 * Prefer static names to dynamically formatted event names, as it helps profiling tools match events through different frames.
		 * @param CommandList Context command list.
		 * @param EventName The event name.
		 *
		 * D3D: PIXBeginEvent
		 * Vulkan : vkCmdBeginDebugUtilsLabelEXT
		 * Metal : pushDebugGroup (see : https://developer.apple.com/documentation/xcode/naming-resources-and-commands)
		 */
		virtual void BeginGPUEvent(ICommandList& CommandList, const std::string& EventName) = 0;
		/**
		 * @brief Always call after a matching BeginGPUEvent. Avoid calling Begin and End in different threads or different command lists that target different execution lanes (queues).
		 * Prefer static names to dynamically formatted event names, as it helps profiling tools match events through different frames.
		 * @param CommandList Context command list.
		 * @param EventName The event name, must be the same as the name used during the call to BeginCPUEvent.
		 *
		 * D3D: PIXEndEvent
		 * Vulkan : vkCmdEndDebugUtilsLabelEXT
		 * Metal : popDebugGroup (see : https://developer.apple.com/documentation/xcode/naming-resources-and-commands)
		 */
		virtual void EndGPUEvent(ICommandList& CommandList, const std::string& EventName) = 0;

		/**
		 *
		 * Windows Pix : PIXSetMarker
		 */
		virtual void SetCPUMarker(const std::string& MarkerName) = 0;
		/**
		 *
		 * Windows Pix : PIXSetMarker
		 * Metal : insertDebugSignpost (see : https://developer.apple.com/documentation/xcode/naming-resources-and-commands)
		 */
		virtual void SetGPUMarker(ICommandList& CommandList, const std::string& MarkerName) = 0;

		virtual const std::string& GetToolName() const = 0;

		/**
		 *
		 * Windows Pix : PIXReportCounter 
		 */
		virtual void SetStatValue(const std::string& StatName, float Value) = 0;

		// TODO : add a SetThreadName method


		static inline constexpr const char* ServiceUniqueName{ "GRAPHICS_PROFILING_SERVICE" };
	};

	static_assert(Earendil::Service::ServiceInterface<IGraphicsProfilingService>);
}

#endif // EARENDIL_CORE_GRAPHICS_GRAPHICS_PROFILING_SERVICE_H