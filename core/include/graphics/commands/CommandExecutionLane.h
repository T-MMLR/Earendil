#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_EXECUTION_LANE_H
#define EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_EXECUTION_LANE_H

#include <cstdint> // std::uint8_t
#include <utility> // std::to_underlying

namespace Earendil::Graphics
{
	// D3D12 virtualizes command lanes/queues. You can create as many as you want of each type, the OS and graphics driver will handle scheduling and sending commands to
	// the actual GPU hardware engines.
	// Vulkan doesn't virtualize its queues, you must query the supported queues using the queue family API
	// That's why we don't provide an API or wrapper type for queues, to avoid forcing a specifi philosphy.

	/**
	 * @brief Enum representing the type of command execution lanes that can be created.
	 * COPY : CPU <-> GPU data transfer
	 * COMPUTE : COPY and compute capabilities
	 * GRAPHICS : COPY, COMPUTE and rendering, also called DIRECT in some APIs
	 * ALL : corresponds to GRAPHICS, just an explicit value
	 * 
	 * They are ordered in increasing capability order. This is important as some code will use the numerical
	 * values of the constant for comparisons.
	 * A.k.a. : queue family in Vulkan, GPU engine in hardware terms, queue type in D3D12
	 */
	enum class CommandExecutionLaneType : std::uint8_t
	{
		COPY,
		COMPUTE,
		GRAPHICS,
		ALL = GRAPHICS
	};

	constexpr bool IsExecutionLaneTypeCompatible(CommandExecutionLaneType Workload, CommandExecutionLaneType LaneCapability)
	{
		return std::to_underlying(Workload) <= std::to_underlying(LaneCapability);
	}
}

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_EXECUTION_LANE_H