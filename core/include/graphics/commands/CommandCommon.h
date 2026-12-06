#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_EXECUTION_LANE_H
#define EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_EXECUTION_LANE_H

#include <common/Bitflag.h> // BitFlag

#include <cstdint> // std::uint8_t
#include <utility> // std::to_underlying

namespace Earendil::Graphics
{
	// D3D12 virtualizes logical command lanes/queues. You can create as many logical queues as you want of each type, the OS and graphics driver will handle scheduling and sending commands to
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
	enum class [[deprecated]] CommandExecutionLaneType : std::uint8_t // TODO : DEPRECATE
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
		/**
		 * @brief
		 * Metal4 : MTLDispatchType::serial
		 */
		DEFAULT,
		/**
		 * @brief Compute workloads can be done on any compute-capable engine (including the graphics engine/queue). This lets the user hint at async compute execution.
		 * Metal4 : MTLDispatchType::concurrent
		 */
		PREFER_ASYNC_COMPUTE_ENGINE,
		/**
		 * @brief Copies and transfers can usually be done on any engine/execution queue supporting transfer/copy. This lets the user hint at the fastest dedicated transfer engine,
		 * usually the COPY/TRANSFER/DMA queue.
		 */
		PREFER_DEDICATED_TRANSFER_ENGINE
	};

	// Maybe rename to capability/domain
	// Helps the implementation choose the actual command list supported features and queue. These are mutually exclusive
	// Unreal Engine equivalent : ERDGPassFlags
	enum class ExecutionDomain : std::uint8_t
	{
		NONE = 0,
		TRANSFER = 1 << 0,
		COMPUTE = 1 << 1,
		GRAPHICS = 1 << 2,
		/**
		 * @brief Neural engines/AI.
		 *
		 * Vulkan : VK_ARM_data_graph
		 */
		MACHINE_LEARNING = 1 << 3,
		/**
		 * @brief On NVIDIA GPUs, since the Turing architecture, a dedicated hardware accelerator for optical flow computation has been added.
		 * NVIDIA Optical Flow Accelerator (OFA) : https://developer.nvidia.com/docs/drive/drive-os/archives/6.0.4/linux/sdk/common/topics/nvmedia_understand/OpticalFlowAccelerator.html
		 */
		OPTICAL_FLOW = 1 << 4,
		// Maybe add VIDEO
		ALL = TRANSFER | COMPUTE | GRAPHICS | MACHINE_LEARNING | OPTICAL_FLOW
	};
}

// Global namespace
ENUM_BITFLAG_OPERATORS(Earendil::Graphics::ExecutionDomain)

static_assert(Earendil::BitFlag<Earendil::Graphics::ExecutionDomain>);

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_EXECUTION_LANE_H