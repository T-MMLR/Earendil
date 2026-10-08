#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_EXECUTION_LANE_H
#define EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_EXECUTION_LANE_H

#include <cstdint> // std::uint8_t
#include <utility> // std::to_underlying

namespace Earendil::Graphics
{
	// D3D12 virtualizes command lanes/queues. You can create as many logical queues as you want of each type, the OS and graphics driver will handle scheduling and sending commands to
	// the actual GPU hardware engines.
	// Vulkan doesn't virtualize its queues, you must query the actual supported queues and maximum count using the queue family API (VkQueueFamilyProperties::queueCount).
	// Each queue family has a set of capability bits (GRAPHICS, COMPUTE, TRANSFER, SPARSE BINDING) set. The TRANSFER only (maybe with sparse binding enabled) is usually the DMA engine, and the fastest for CPU <-> GPU data transfers.
	// You can then create these logical queues (VkQueue), respecting the limit and giving each a priority weight ([0 ; 1]).
	// That's why we don't provide an API or wrapper type for queues, to avoid forcing a specific philosophy.
	// A modern GPU usually has :
	// - graphics engine (rasterizer, ROP, Input Assembler, geometry processing, fixed function tessellator)
	// - compute engine (shader execution, graphics or compute)
	// - copy/transfer/blit engines : MMU/DMA over PCIe
	// - video encoding/decoding
	// - neural/AI engines
	// Several of these queues/engines may or may not be available on the GPU.
	// See : https://vulkan.gpuinfo.org/ for vulkan stats, compare and see Queue Families tab

	/**
	 * @brief Enum representing the type of command execution lanes/queues that can be created.
	 * TRANSFER : CPU <-> GPU and cross queue data transfer, also called COPY in D3D12
	 * COMPUTE : TRANSFER and compute capabilities
	 * GRAPHICS : TRANSFER, COMPUTE and rendering, also called DIRECT in some APIs
	 * ALL : corresponds to GRAPHICS, just an explicit value
	 * 
	 * They are ordered in increasing capability order. This is important as some code will use the numerical
	 * values of the constant for comparisons.
	 * A.k.a. : queue family in Vulkan, GPU engine in hardware terms, queue type in D3D12.
	 * 
	 * In the Vulkan spec, each command has a "Supported Queue Types" field.
	 * 
	 * Metal4 doesn't provide the exact same level of abstraction. There is a single MTL4CommandQueue type, but it relies on distinct encoders :
	 * - MTL4RenderCommandEncoder (GRAPHICS)
	 * - MTL4ComputeCommandEncoder (COMPUTE + TRANSFER + ACCELERATION STRUCTURE BUILD)
	 * - MTL4MachineLearningCommandEncoder (NEURAL NETWORK)
	 * 
	 * See : https://gpuopen.com/learn/concurrent-execution-asynchronous-queues/
	 * See : https://www.khronos.org/assets/uploads/developers/library/2016-vulkan-devday-uk/9-Asynchonous-compute.pdf
	 */
	enum class CommandExecutionLaneType : std::uint8_t
	{
		/**
		 * @brief 
		 * 
		 * Can access main system memory the fastest, using DMA.
		 * 
		 * D3D12 : D3D12_COMMAND_LIST_TYPE_COPY
		 * Vulkan : VK_QUEUE_TRANSFER_BIT
		 */
		TRANSFER,
		/**
		 * @brief 
		 * 
		 * D3D12 : D3D12_COMMAND_LIST_TYPE_COMPUTE
		 * Vulkan : VK_QUEUE_COMPUTE_BIT
		 */
		COMPUTE,
		/**
		 * @brief 
		 * 
		 * D3D12 : D3D12_COMMAND_LIST_TYPE_DIRECT
		 * Vulkan : VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT
		 */
		GRAPHICS,
		ALL = GRAPHICS
	};

	// This doesn't work on Vulkan
	constexpr bool IsExecutionLaneTypeCompatible(CommandExecutionLaneType Workload, CommandExecutionLaneType LaneCapability)
	{
		return std::to_underlying(Workload) <= std::to_underlying(LaneCapability);
	}

	// Maybe rename to capability/domain
	// Helps the implementation choose the actual command list supported features and queue
	// Unreal Engine equivalent : ERDGPassFlags
	enum class CommandWorkloadType
	{
		TRANSFER,
		COMPUTE,
		GRAPHICS,
		MACHINE_LEARNING,
		/**
		 * @brief On NVIDIA GPUs, since the Turing architecture, a dedicated hardware accelerator for optical flow computation has been added.
		 * NVIDIA Optical Flow Accelerator (OFA) : https://developer.nvidia.com/docs/drive/drive-os/archives/6.0.4/linux/sdk/common/topics/nvmedia_understand/OpticalFlowAccelerator.html
		 */
		OPTICAL_FLOW
	};

	/**
	 * @brief See : https://microsoft.github.io/DirectX-Specs/d3d/D3D12EnhancedBarriers.html#equivalent-d3d12_barrier_sync-bit-for-each-d3d12_resource_states-bit
	 */
	enum class CommandStageSynchronization
	{
		/**
		 * @brief 
		 * 
		 * D3D12 : D3D12_BARRIER_SYNC_NONE
		 * Vulkan : VK_PIPELINE_STAGE_2_NONE 
		 */
		NO_STAGE_SYNCHRONIZATION,
		/** 
		 * https://learn.microsoft.com/en-us/windows/win32/direct3d11/d3d10-graphics-programming-guide-input-assembler-stage
		 * 
		 * D3D12 enhanced barrier : D3D12_BARRIER_SYNC_INDEX_INPUT
		 * D3D12 legacy barrier : D3D12_RESOURCE_STATE_INDEX_BUFFER
		 * Vulkan : VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT (= VK_PIPELINE_STAGE_2_INDEX_INPUT_BIT + VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT)
		 */
		INPUT_ASSEMBLER,
		VERTEX_SHADER,
		PIXEL_SHADER,
		// TODO : what about mesh shaders, amplification shaders, all tesselation related shaders, geometry shaders
		DEPTH_STENCIL_ATTACHMENT,
		RENDER_TARGET_ATTACHMENT,
		COMPUTE,
		RAYTRACING_SHADER,
		TRANSFER,
		RESOLVE_MSAA,
		/**
		 * @brief 
		 * 
		 * Vulkan : VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT
		 */
		EXECUTE_INDIRECT,
		PREDICATION,
		CLEAR_UAV,

	};

	enum class CommandMemoryAccessSynchronization
	{
		
	};

	/**
	 * @brief Used when creating a command list, to help the implementation choose an execution engine/queue.
	 * 
	 * Implementations can therefore choose to execute the command list on an async compute queue or a transfer/copy/DMA dedicated queue for best performance.
	 * Implementations are free to ignore this hint if unsupported.
	 * Implementations are responsible for checking if the type of hint provided is compatible with other settings and registered commands of the command list
	 * (such as returning an error if trying to execute graphics command while requesting PREFER_DEDICATED_TRANSFER_ENGINE).
	 */
	enum class CommandListExecutionHint
	{
		DEFAULT,
		PREFER_ASYNC_COMPUTE_ENGINE,
		PREFER_DEDICATED_TRANSFER_ENGINE
	};
}

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_EXECUTION_LANE_H