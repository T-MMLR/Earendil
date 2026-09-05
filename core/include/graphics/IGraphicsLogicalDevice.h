#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_IGRAPHICS_LOGICAL_DEVICE_H
#define EARENDIL_CORE_GRAPHICS_IGRAPHICS_LOGICAL_DEVICE_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <graphics/commands/CommandExecutionLane.h> // CommandExecutionLaneType
#include <graphics/commands/ICommandList.h> // ICommandList, IDirectCommandList, CommandListType
#include <graphics/CommandBufferAllocator.h> // ICommandBufferAllocator

#include <memory> // std::unique_ptr, std::shared_ptr

namespace Earendil::Graphics
{
	// Forward declarations
	class IGraphicsDevice;

	namespace Resources
	{
		class ResourceManager;
	}

	/**
	 * @brief Represents a logical device : an object that provides low-level graphics API features.
	 * DXGI : ID3D12DeviceX
	 * Vulkan : vk::Device
	 */
	class EARENDIL_API IGraphicsLogicalDevice
	{
	public:
		IGraphicsLogicalDevice() noexcept;
		virtual ~IGraphicsLogicalDevice() = default;

		/**
		 * @brief Getter to the IGraphicsDevice that created this.
		 * @return The IGraphicsDevice instance that was used to create this logical device. 
		 */
		[[nodiscard]] virtual IGraphicsDevice& GetUnderlyingGraphicsDevice() const = 0;

		// Implementations can pool those
		[[nodiscard]] virtual std::shared_ptr<ICommandBufferAllocator> CreateCommandAllocator(CommandExecutionLaneType Lane, CommandListType Type) const = 0;
		[[nodiscard]] virtual std::unique_ptr<ICommandList> CreateCommandList(CommandExecutionLaneType Lane, CommandListType Type, ICommandBufferAllocator& Allocator) = 0;
		[[nodiscard]] virtual void SubmitCommandList(IDirectCommandList& CommandList) = 0;

		Resources::ResourceManager& GetResourceManager();
		const Resources::ResourceManager& GetResourceManager() const;

	private:
		std::unique_ptr<Earendil::Graphics::Resources::ResourceManager> ResourceManagerInstance;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_IGRAPHICS_LOGICAL_DEVICE_H