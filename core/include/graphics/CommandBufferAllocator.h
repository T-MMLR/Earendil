#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMAND_BUFFER_ALLOCATOR_H
#define EARENDIL_CORE_GRAPHICS_COMMAND_BUFFER_ALLOCATOR_H

namespace Earendil::Graphics
{
	/**
	 * These are usually "opaque" objects. We can't really control how or where the memory is allocated. Hence the minimal interface here.
	 * 
	 * D3D12 : ID3D12CommandAllocator 
	 * Vulkan : VkCommandPool (https://docs.vulkan.org/refpages/latest/refpages/source/VkCommandPool.html)
	 * Metal : MTL4CommandAllocator
	 */
	class ICommandBufferAllocator
	{
	public:
		/**
		 * Resets the command buffer allocator, so that the command buffers can be reused.
		 * The command buffers are put in their initial state again. Don't call unless you are sure that all command buffers can be reset.
		 * 
		 * Calling it with true is equivalent to calling vkFreeCommandBuffers on each individual command buffer.
		 * 
		 * Vulkan : vkResetCommandPool (note : disambiguation about VK_COMMAND_POOL_RESET_RELEASE_RESOURCES_BIT needed)
		 * 
		 * @param FreeAllMemoryToSystem If true, frees the command buffers to system memory, instead or reusing the memory for the command buffer reallocations.
		 */
		virtual void Reset(bool FreeAllMemoryToSystem) = 0;

		/**
		 * Frees unused memory back to the system. When allocating command buffers and calling Reset (with false),
		 * and recording commands in the same command buffers, the ICommandBufferAllocator's internal memory pool might still be large.
		 * Calling this frees the remaining memory to the system.
		 * 
		 * This may be expensive.
		 * 
		 * Vulkan : vkTrimCommandPool (flags are unused for now)
		 * D3D12 : no equivalent
		 */
		virtual void FreeUnusedMemoryToSystem() = 0;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_COMMAND_BUFFER_ALLOCATOR_H