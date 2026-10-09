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
	// Helps the implementation choose the actual command list supported features and queue. These are mutually exclusive
	// Unreal Engine equivalent : ERDGPassFlags
	enum class ExecutionDomain
	{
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
		OPTICAL_FLOW = 1 << 4
		// Maybe add VIDEO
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

	/**
	 * @brief Handles memory access synchronization : visibility and availability.
	 * 
	 * D3D12 : D3D12_BARRIER_ACCESS (enhanced barrier), D3D12_RESOURCE_STATE (old API)
	 * Vulkan : VkAccessFlagBits2 / vk::AccessFlagBits2
	 * 
	 * See : https://docs.vulkan.org/guide/latest/decoder_ring.html
	 */
	enum class CommandMemoryAccessSynchronizationFlags
	{
		/**
		 * D3D12 : D3D12_BARRIER_ACCESS_NO_ACCESS
		 * Vulkan : VK_ACCESS_2_NONE
		 */
		NO_ACCESS = 0,
		/**
		 * D3D12 : D3D12_BARRIER_ACCESS_VERTEX_BUFFER
		 * Vulkan : VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT
		 */
		READ_VERTEX_BUFFER = 1 << 0,
		/**
		 * Indicates a buffer resource is read as an index buffer in the execution lane/queue.
		 * Only applicable to INPUT_ASSEMBLER stage.
		 *
		 * D3D12 : D3D12_BARRIER_ACCESS_INDEX_BUFFER
		 * Vulkan : VK_ACCESS_2_INDEX_READ_BIT
		 */
		READ_INDEX_BUFFER = 1 << 1,
		/**
		 * Indicates a buffer resource is read as a uniform buffer in the execution lane/queue.
		 * In D3D12 : uniform buffer = constant buffer
		 *
		 * D3D12 : D3D12_BARRIER_ACCESS_CONSTANT_BUFFER
		 * Vulkan : VK_ACCESS_2_UNIFORM_READ_BIT
		 */
		READ_UNIFORM_BUFFER = 1 << 2,
		/**
		 * Indicates a texture resource is used as a color render target attachment (writing), or during a MSAA resolve operation.
		 * Vulkan, through its legacy renderpass API, makes a distinction between input (read-only) and output (render target) attachments.
		 *
		 * Vulkan therefore also has a dedicated read flag : VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, which we don't expose. A render target is read during blending operations ("source" operand),
		 * logic operations ("source" operand) or when using tiled rendering, a shader can read the tile's current render target values.
		 *
		 * D3D12 : D3D12_BARRIER_ACCESS_RENDER_TARGET
		 * Vulkan : VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT
		 */
		WRITE_RENDER_TARGET = 1 << 3,
		/**
		 * D3D12 : no equivalent
		 * Vulkan : VK_ACCESS_2_COLOR_ATTACHMENT_READ_NONCOHERENT_BIT_EXT (advanced blending operations for output merger : VK_EXT_blend_operation_advanced)
		 */
		__TODO__READ_RENDER_TARGET,
		/**
		 * For depth/stencil attachments, both D3D12 and Vulkan make the distinction between read and write accesses.
		 *
		 * Written to by depth/stencil operations during rasterization; explicit shader writes using system value semantics (SV_Depth, SV_DepthGreaterEqual, SV_DepthLessEqual, SV_StencilRef) or initial value load and store (during early or late fragment test)
		 *
		 * D3D12 : D3D12_BARRIER_ACCESS_DEPTH_STENCIL_WRITE
		 * Vulkan : VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT
		 */
		WRITE_DEPTH_STENCIL = 1 << 4,
		/**
		 * Read-only depth/stencil attachment.
		 *
		 * D3D12 : D3D12_BARRIER_ACCESS_DEPTH_STENCIL_READ
		 * Vulkan : VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT
		 */
		READ_DEPTH_STENCIL = 1 << 5,
		/**
		 * RWTexture2D <=> VK_DESCRIPTOR_TYPE_STORAGE_IMAGE
		 * RWStructuredBuffer <=> VK_DESCRIPTOR_TYPE_STORAGE_BUFFER
		 * RWBuffer<X> (typed UAV) <=> VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER
		 *
		 * In Vulkan : UniformXXX = read-only and StorageXXX = read write
		 *
		 * D3D12 : D3D12_BARRIER_ACCESS_UNORDERED_ACCESS (Unordered Access View), RasterizerOrderedRenderTargetView/RasterizerOrderedTexture2D/RasterizerOrderedStructuredBuffer (ROV)
		 * Vulkan : VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT (applies to storage images, storage buffers, storage texel buffers)
		 */
		READ_WRITE_SHADER_UAV = 1 << 6,
		/**
		 * D3D12 : D3D12_BARRIER_ACCESS_SHADER_RESOURCE
		 * Vulkan : VK_ACCESS_2_SHADER_STORAGE_READ_BIT (sampled images and uniform texel buffers = Buffer<X> in HLSL) and VK_ACCESS_2_SHADER_SAMPLED_READ_BIT (storage images, storage buffers, storage texel buffers)
		 */
		READ_SHADER_RESOURCE = 1 << 7,
		/**
		 * Indicates that the buffer resource will be used as a stream output write target.
		 * 
		 * OpenGL/Vulkan Transform Feedback = D3D12 Stream Output
		 *
		 * D3D12 : D3D12_BARRIER_ACCESS_STREAM_OUTPUT
		 * Vulkan : VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT
		 */
		WRITE_STREAM_OUTPUT,
		/**
		 * D3D12 : D3D12_BARRIER_ACCESS_INDIRECT_ARGUMENT
		 * Vulkan : VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT
		 */
		READ_INDIRECT_DRAW_ARGUMENT_BUFFER,
		/**
		 * Indicates that the buffer resource will be read as a predication for conditional rendering.
		 * 
		 * D3D12 : D3D12_BARRIER_ACCESS_PREDICATION
		 * Vulkan : VK_ACCESS_2_CONDITIONAL_RENDERING_READ_BIT_EXT and VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT and VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT
		 */
		READ_PREDICATION_CONDITIONAL_RENDERING,
		/**
		 * Indicates the resource is written to (destination) during a transfer/copy or clear operation.
		 * 
		 * D3D12 : D3D12_BARRIER_ACCESS_COPY_DEST
		 * Vulkan : VK_ACCESS_2_TRANSFER_WRITE_BIT (also applies to MSAA resolve)
		 */
		COPY_TRANSFER_DEST,
		/**
		 * Indicates the resource is read and used as the source of a transfer/copy operation.
		 * 
		 * D3D12 : D3D12_BARRIER_ACCESS_COPY_SOURCE
		 * Vulkan : VK_ACCESS_2_TRANSFER_READ_BIT
		 */
		COPY_TRANSFER_SRC,
		/**
		 * D3D12 : D3D12_BARRIER_ACCESS_RESOLVE_DEST
		 * Vulkan : VK_ACCESS_2_TRANSFER_WRITE_BIT (also applies to transfer writes)
		 */
		MSAA_RESOLVE_DEST,
		/**
		 * D3D12 : D3D12_BARRIER_ACCESS_RESOLVE_SOURCE
		 * Vulkan : VK_ACCESS_2_TRANSFER_READ_BIT (also applies to transfer reads)
		 */
		MSAA_RESOLVE_SRC,
		/**
		 * D3D12 : D3D12_BARRIER_ACCESS_RAYTRACING_ACCELERATION_STRUCTURE_READ
		 * Vulkan : VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR
		 */
		RAYTRACING_ACCELERATION_STRUCTURE_READ,
		/**
		 * Indicates that the buffer resource is used as the destination scratch buffer for a raytracing acceleration structure build, update or copy operation.
		 * 
		 * D3D12 : D3D12_BARRIER_ACCESS_RAYTRACING_ACCELERATION_STRUCTURE_WRITE
		 * Vulkan : VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR
		 */
		RAYTRACING_ACCELERATION_STRUCTURE_WRITE,
		/**
		 * VRS (cross vendor, most supported) : VK_ACCESS_2_FRAGMENT_SHADING_RATE_ATTACHMENT_READ_BIT_KHR and D3D12_BARRIER_ACCESS_SHADING_RATE_SOURCE
		 * Fragment Density Map : VK_ACCESS_2_FRAGMENT_DENSITY_MAP_READ_BIT_EXT (equivalent feature, older, mostly ARM architectures, less supported and different implementation)
		 * 
		 * VRS allows to combine several shading rate sources.
		 * FDM supports only one fragment density map, which can either be generated by the CPU or by the GPU (if dynamic fragment density map is supported).
		 * 
		 * Vulkan : VK_KHR_fragment_shading_rate
		 * Vulkan : VK_EXT_fragment_density_map
		 * 
		 * D3D12 : D3D12_BARRIER_ACCESS_SHADING_RATE_SOURCE
		 * Vulkan : VK_ACCESS_2_FRAGMENT_SHADING_RATE_ATTACHMENT_READ_BIT_KHR and VK_ACCESS_2_FRAGMENT_DENSITY_MAP_READ_BIT_EXT
		 */
		READ_SHADING_RATE_TEXTURE,
		READ_OPACITY_MICROMAP,
		WRITE_OPACITY_MICROMAP,
		// HOST_READ (Vulkan VK_ACCESS_2_HOST_READ_BIT, no D3D12 equivalent) for Map/Unmap, Readback
		// HOST_WRITE (Vulkan VK_ACCESS_2_HOST_WRITE_BIT, no D3D12 equivalent) for Map/Unmap, WriteToSubresource, ReBAR/GPU upload heap
		// VK_ACCESS_2_COMMAND_PREPROCESS_READ_BIT_NV (VK_NV_device_generated_commands and vendor agnostic VK_EXT_device_generated_commands)
		// VK_ACCESS_2_COMMAND_PREPROCESS_WRITE_BIT_NV (VK_NV_device_generated_commands and vendor agnostic VK_EXT_device_generated_commands)
		/**
		 * Vulkan : VK_ACCESS_2_MEMORY_READ_BIT
		 */
		ALL_READ,
		/**
		 * Vulkan : VK_ACCESS_2_MEMORY_WRITE_BIT
		 */
		ALL_WRITE,
		ALL,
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
		/**
		 * @brief Some compute workloads can be done on any engine. This lets the user hint at async compute execution.
		 */
		PREFER_ASYNC_COMPUTE_ENGINE,
		/**
		 * @brief Copies and transfers can usually be done on any engine/execution queue. This lets the user hint at the fastest dedicated transfer engine,
		 * usually the COPY/TRANSFER/DMA queue.
		 */
		PREFER_DEDICATED_TRANSFER_ENGINE
	};
}

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_EXECUTION_LANE_H