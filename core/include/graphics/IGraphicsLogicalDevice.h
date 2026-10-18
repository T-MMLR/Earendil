#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_IGRAPHICS_LOGICAL_DEVICE_H
#define EARENDIL_CORE_GRAPHICS_IGRAPHICS_LOGICAL_DEVICE_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <graphics/commands/ICommandExecutionLane.h> // ExecutionDomain
#include <graphics/commands/ICommandList.h> // ICommandList, IDirectCommandList, CommandListType
#include <graphics/commands/ICommandEncoder.h> // ICommandEncoder
#include <graphics/commands/ICommandExecutionLane.h> // ICommandExecutionLane

#include <cstdint> // std::uint32_t
#include <memory> // std::unique_ptr, std::shared_ptr
#include <optional> // std::optional

namespace Earendil::Graphics
{
	// Forward declarations
	class IGraphicsDevice;
	class MultisampleDesc;
	class ResourceFormat;

	namespace Resources
	{
		class ResourceManager;
	}

	/**
	 * @brief Represents a logical device : an object that provides low-level graphics API features.
	 * DXGI : ID3D12DeviceX
	 * Vulkan : vk::Device
	 * Metal : MTLDevice
	 */
	class IGraphicsLogicalDevice
	{
	public:
		EARENDIL_API IGraphicsLogicalDevice() noexcept;
		virtual ~IGraphicsLogicalDevice() = default;

		/**
		 * @brief Getter to the IGraphicsDevice that created this.
		 * @return The IGraphicsDevice instance that was used to create this logical device. 
		 */
		[[nodiscard]] virtual IGraphicsDevice& GetUnderlyingGraphicsDevice() const = 0;

		// Implementations can pool those
		[[nodiscard]] virtual std::shared_ptr<ICommandEncoder> CreateCommandAllocator(CommandListType Type) const = 0;
		[[nodiscard]] virtual std::shared_ptr<ICommandExecutionLane> GetCommandExecutionLane(ExecutionDomain CompatibleExecution) const = 0;
		[[nodiscard]] virtual std::unique_ptr<ICommandList> CreateCommandList(CommandExecutionLaneType Lane, CommandListType Type, CommandListExecutionHint Execution, ICommandEncoder& InitialEncoder) = 0;
		/**
		 * @brief Check support for texture multisample, with explicit samples and quality level.
		 * If multisampling is not supported at all by the implementation (implementations should check GraphicsDeviceFeatures::SupportsMultisampling), retuns false.
		 * @param Format Texture format.
		 * @param Desc Multisample desc (samples count and quality level).
		 * @return Whether that multisampling setting is supported on a texture using that format.
		 */
		// TODO : pass resource flags and resource types for better check
		[[nodiscard]] virtual bool SupportsMultisampleDesc(ResourceFormat& Format, MultisampleDesc& Desc) = 0;
		[[nodiscard]] virtual std::optional<std::uint32_t> GetMaxSupportedMultisampleQuality(ResourceFormat& Format, std::uint32_t SamplesCount) = 0;
		/**
		 * @brief Programmatically cause the logical device to be lost. It can call a specialized API or just do an invalid workload that the graphics API will
		 * detect and remove the device.
		 * 
		 * Should only be used for debugging and testing how the application recovers after losing the device.
		 * 
		 * D3D12 : ID3D12Device5::RemoveDevice
		 * @return true if the removal was carried out successfully, false if unsupported.
		 */
		[[nodiscard]] virtual bool DebugRemoveDevice() = 0;

		EARENDIL_API Resources::ResourceManager& GetResourceManager();
		EARENDIL_API const Resources::ResourceManager& GetResourceManager() const;

	private:
		std::unique_ptr<Earendil::Graphics::Resources::ResourceManager> ResourceManagerInstance;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_IGRAPHICS_LOGICAL_DEVICE_H