#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_SYNCHRONIZATION_SYNCHRONIZATION_COMMON_H
#define EARENDIL_CORE_GRAPHICS_SYNCHRONIZATION_SYNCHRONIZATION_COMMON_H

#include <common/Asserts.h> // ASSERT_EQUAL
#include <common/Bitflag.h> // ENUM_BITFLAG_OPERATORS

#include <graphics/commands/CommandCommon.h> // ExecutionDomain
#include <graphics/resources/ResourceCreationDesc.h> // ResourceHandle, SubResourceRange

#include <cstdint> // std::uint16_t, std::uint32_t
#include <utility> // std::move
#include <type_traits> // std::underlying_type_t

namespace Earendil::Graphics
{
	/**
	 * @brief See : https://microsoft.github.io/DirectX-Specs/d3d/D3D12EnhancedBarriers.html#equivalent-d3d12_barrier_sync-bit-for-each-d3d12_resource_states-bit
	 *
	 * D3D12 : D3D12_BARRIER_SYNC (enhanced barrier), D3D12_RESOURCE_STATE (old API)
	 * Vulkan : VkPipelineStageFlagBits2
	 */
	enum class StageSynchronizationFlags : std::uint16_t
	{
		/**
		 * @brief
		 *
		 * D3D12 : D3D12_BARRIER_SYNC_NONE
		 * Vulkan : VK_PIPELINE_STAGE_2_NONE
		 */
		NO_STAGE_SYNCHRONIZATION = 0,
		/**
		 * https://learn.microsoft.com/en-us/windows/win32/direct3d11/d3d10-graphics-programming-guide-input-assembler-stage
		 *
		 * D3D12 enhanced barrier : D3D12_BARRIER_SYNC_INDEX_INPUT
		 * D3D12 legacy barrier : D3D12_RESOURCE_STATE_INDEX_BUFFER
		 * Vulkan : VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT (= VK_PIPELINE_STAGE_2_INDEX_INPUT_BIT + VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT)
		 */
		INPUT_ASSEMBLER = 1 << 0,
		VERTEX_SHADER = 1 << 1,
		PIXEL_SHADER = 1 << 2,
		// TODO : what about mesh shaders, amplification shaders, all tesselation related shaders, geometry shaders
		/**
		 * D3D12 : D3D12_BARRIER_SYNC_DEPTH_STENCIL
		 */
		DEPTH_STENCIL_ATTACHMENT = 1 << 3,
		/**
		 * D3D12 : D3D12_BARRIER_SYNC_RENDER_TARGET
		 */
		RENDER_TARGET_ATTACHMENT = 1 << 4,
		/**
		 * D3D12 : D3D12_BARRIER_SYNC_COMPUTE_SHADING
		 */
		COMPUTE = 1 << 5,
		RAYTRACING_SHADER = 1 << 6,
		TRANSFER = 1 << 7,
		RESOLVE_MSAA = 1 << 8,
		/**
		 * @brief
		 *
		 * D3D12 : D3D12_BARRIER_SYNC_EXECUTE_INDIRECT
		 * Vulkan : VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT
		 */
		EXECUTE_INDIRECT = 1 << 9,
		PREDICATION = 1 << 10,
		CLEAR_UAV = 1 << 11,

	};

	/**
	 * @brief Handles memory access synchronization : visibility and availability.
	 *
	 * D3D12 : D3D12_BARRIER_ACCESS (enhanced barrier), D3D12_RESOURCE_STATE (old API)
	 * Vulkan : VkAccessFlagBits2 / vk::AccessFlagBits2
	 *
	 * See : https://docs.vulkan.org/guide/latest/decoder_ring.html
	 */
	enum class MemoryAccessSynchronizationFlags : std::uint32_t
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
		 // __TODO__READ_RENDER_TARGET,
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
		WRITE_STREAM_OUTPUT = 1 << 8,
		/**
		 * D3D12 : D3D12_BARRIER_ACCESS_INDIRECT_ARGUMENT
		 * Vulkan : VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT
		 */
		READ_INDIRECT_DRAW_ARGUMENT_BUFFER = 1 << 9,
		/**
		 * Indicates that the buffer resource will be read as a predication for conditional rendering.
		 *
		 * D3D12 : D3D12_BARRIER_ACCESS_PREDICATION
		 * Vulkan : VK_ACCESS_2_CONDITIONAL_RENDERING_READ_BIT_EXT and VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT and VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT
		 */
		READ_PREDICATION_CONDITIONAL_RENDERING = 1 << 10,
		/**
		 * Indicates the resource is written to (destination) during a transfer/copy or clear operation.
		 *
		 * D3D12 : D3D12_BARRIER_ACCESS_COPY_DEST
		 * Vulkan : VK_ACCESS_2_TRANSFER_WRITE_BIT (also applies to MSAA resolve)
		 */
		COPY_TRANSFER_DEST = 1 << 11,
		/**
		 * Indicates the resource is read and used as the source of a transfer/copy operation.
		 *
		 * D3D12 : D3D12_BARRIER_ACCESS_COPY_SOURCE
		 * Vulkan : VK_ACCESS_2_TRANSFER_READ_BIT
		 */
		COPY_TRANSFER_SRC = 1 << 12,
		/**
		 * D3D12 : D3D12_BARRIER_ACCESS_RESOLVE_DEST
		 * Vulkan : VK_ACCESS_2_TRANSFER_WRITE_BIT (also applies to transfer writes)
		 */
		MSAA_RESOLVE_DEST = 1 << 13,
		/**
		 * D3D12 : D3D12_BARRIER_ACCESS_RESOLVE_SOURCE
		 * Vulkan : VK_ACCESS_2_TRANSFER_READ_BIT (also applies to transfer reads)
		 */
		MSAA_RESOLVE_SRC = 1 << 14,
		/**
		 * D3D12 : D3D12_BARRIER_ACCESS_RAYTRACING_ACCELERATION_STRUCTURE_READ
		 * Vulkan : VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR
		 */
		RAYTRACING_ACCELERATION_STRUCTURE_READ = 1 << 15,
		/**
		 * Indicates that the buffer resource is used as the destination scratch buffer for a raytracing acceleration structure build, update or copy operation.
		 *
		 * D3D12 : D3D12_BARRIER_ACCESS_RAYTRACING_ACCELERATION_STRUCTURE_WRITE
		 * Vulkan : VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR
		 */
		RAYTRACING_ACCELERATION_STRUCTURE_WRITE = 1 << 16,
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
		READ_SHADING_RATE_TEXTURE = 1 << 17,
		READ_OPACITY_MICROMAP = 1 << 18,
		WRITE_OPACITY_MICROMAP = 1 << 19,
		// HOST_READ (Vulkan VK_ACCESS_2_HOST_READ_BIT, no D3D12 equivalent) for Map/Unmap, Readback
		// HOST_WRITE (Vulkan VK_ACCESS_2_HOST_WRITE_BIT, no D3D12 equivalent) for Map/Unmap, WriteToSubresource, ReBAR/GPU upload heap
		// VK_ACCESS_2_COMMAND_PREPROCESS_READ_BIT_NV (VK_NV_device_generated_commands and vendor agnostic VK_EXT_device_generated_commands)
		// VK_ACCESS_2_COMMAND_PREPROCESS_WRITE_BIT_NV (VK_NV_device_generated_commands and vendor agnostic VK_EXT_device_generated_commands)
		/**
		 * Vulkan : VK_ACCESS_2_MEMORY_READ_BIT
		 */
		 // ALL_READ,
		 /**
		  * Vulkan : VK_ACCESS_2_MEMORY_WRITE_BIT
		  */
		  // ALL_WRITE
	};

}

// Global namespace
ENUM_BITFLAG_OPERATORS(Earendil::Graphics::StageSynchronizationFlags)
ENUM_BITFLAG_OPERATORS(Earendil::Graphics::MemoryAccessSynchronizationFlags)

namespace Earendil::Graphics
{
	[[nodiscard]] constexpr std::underlying_type_t<ExecutionDomain> GetRequiredExecutionDomainMask(std::underlying_type_t<StageSynchronizationFlags> Stages) noexcept
	{
		using S = StageSynchronizationFlags;
		constexpr S GRAPHICS_STAGES{ S::INPUT_ASSEMBLER | S::VERTEX_SHADER | S::PIXEL_SHADER | S::DEPTH_STENCIL_ATTACHMENT | S::RENDER_TARGET_ATTACHMENT | S::RESOLVE_MSAA };
		constexpr S COMPUTE_STAGES{ S::COMPUTE | S::RAYTRACING_SHADER | S::EXECUTE_INDIRECT | S::PREDICATION | S::CLEAR_UAV };

		ExecutionDomain domain{ ExecutionDomain::NONE };
		if ((Stages & std::to_underlying(GRAPHICS_STAGES)) != 0)
		{
			domain |= ExecutionDomain::GRAPHICS;
		}
		if ((Stages & std::to_underlying(COMPUTE_STAGES)) != 0)
		{
			domain |= ExecutionDomain::COMPUTE;
		}
		if (HasFlag(Stages, S::TRANSFER))
		{
			domain |= ExecutionDomain::TRANSFER;
		}
		return std::to_underlying(domain);
	}

	struct Dependency
	{
	public:
		/**
		 * @brief Can be left at default/unset/empty to indicate a global dependency not tied to a specific resource.
		 * 
		 * Test with the member method IsValid().
		 */
		Resources::ResourceHandle Resource;
		/**
		 * @brief Subresource range of the resource identified by the member field Resource.
		 * 
		 * Ignore if Resource is not set (test with IsValid()).
		 */
		Resources::SubResourceRange SubResource;

		std::underlying_type_t<StageSynchronizationFlags> SourcesStage;
		std::underlying_type_t<StageSynchronizationFlags> DestinationStage;

		std::underlying_type_t<MemoryAccessSynchronizationFlags> SourceAccess;
		std::underlying_type_t<MemoryAccessSynchronizationFlags> DestinationAccess;

	private:
		// Split barriers are always supported on D3D12, but we can feature test for the optional enhanced barrier API
		enum class DependencyType
		{
			/**
			 * @brief This is the default mode and always supported : the dependency/barrier is executed as-is.
			 */
			FULL,
			/**
			 * @brief This is the begin (a.k.a. queue release) part of a split barrier.
			 * 
			 * If split barriers are not supported check (GraphicsDeviceFeatures::SupportsSplitResourceBarriers), the begin part will be ignored.
			 */
			SPLIT_BEGIN_RELEASE,
			/**
			 * @brief This is the end (a.k.a. queue acquire) part of a split barrier.
			 * 
			 * If split barriers are not supported check (GraphicsDeviceFeatures::SupportsSplitResourceBarriers), the begin part will be ignored, only this end part will be executed,
			 * leading to the same behavior as the default "full" dependency/barrier.
			 */
			SPLIT_END_ACQUIRE,
		} Type{ DependencyType::FULL };

	public:
		[[nodiscard]] Dependency ToBeginSplitDependency() const&
		{
			ASSERT_EQUAL(Type, DependencyType::FULL);
			Dependency copy{ *this };
			copy.Type = DependencyType::SPLIT_BEGIN_RELEASE;
			return copy;
		}

		[[nodiscard]] Dependency ToBeginSplitDependency()&&
		{
			ASSERT_EQUAL(Type, DependencyType::FULL);
			Type = DependencyType::SPLIT_BEGIN_RELEASE;
			return std::move(*this);
		}

		[[nodiscard]] Dependency ToEndSplitDependency() const&
		{
			ASSERT_EQUAL(Type, DependencyType::SPLIT_BEGIN_RELEASE);
			Dependency copy{ *this };
			copy.Type = DependencyType::SPLIT_END_ACQUIRE;
			return copy;
		}

		[[nodiscard]] Dependency ToEndSplitDependency()&&
		{
			ASSERT_EQUAL(Type, DependencyType::SPLIT_BEGIN_RELEASE);
			Type = DependencyType::SPLIT_END_ACQUIRE;
			return std::move(*this);
		}

		[[nodiscard]] bool IsSplit() const
		{
			return Type != DependencyType::FULL;
		}

		[[nodiscard]] bool IsSplitBegin() const
		{
			return Type == DependencyType::SPLIT_BEGIN_RELEASE;
		}

		[[nodiscard]] constexpr std::underlying_type_t<ExecutionDomain> GetRequiredExecutionDomainMask() const noexcept
		{
			// For the very specific case of cross queue resource ownership transfer, we can just get the domain mask from the corresponding stages
			// As this is not yet represented, this is commented out
			/*if (IsSplit()) // We should add a condition like && IsCrossQueueOwnershipTransfer()
			{
				return Type == DependencyType::SPLIT_BEGIN_RELEASE ? Graphics::GetRequiredExecutionDomainMask(SourcesStage) : Graphics::GetRequiredExecutionDomainMask(DestinationStage);
			}*/
			return Graphics::GetRequiredExecutionDomainMask(SourcesStage) | Graphics::GetRequiredExecutionDomainMask(DestinationStage);
		}
	};
}

#endif // EARENDIL_CORE_GRAPHICS_SYNCHRONIZATION_SYNCHRONIZATION_COMMON_H