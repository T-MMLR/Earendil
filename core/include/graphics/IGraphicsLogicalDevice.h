#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_IGRAPHICS_LOGICAL_DEVICE_H
#define EARENDIL_CORE_GRAPHICS_IGRAPHICS_LOGICAL_DEVICE_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <graphics/commands/CommandCommon.h> // ExecutionDomain, CommandListExecutionHint
#include <graphics/commands/ICommandList.h> // ICommandList, IDirectCommandList, CommandListType
#include <graphics/synchronization/Fence.h> // CommandSubmissionSync

#include <cstdint> // std::uint32_t
#include <memory> // std::unique_ptr, std::shared_ptr
#include <optional> // std::optional
#include <string> // std::string
#include <span> // std::span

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

		[[nodiscard]] virtual std::unique_ptr<ICommandList> CreateCommandList(CommandListType Type, std::underlying_type_t<ExecutionDomain> DomainRestrictionMask = std::to_underlying(ExecutionDomain::ALL)) = 0;
		[[nodiscard]] virtual Earendil::EmptyResult<std::string> SubmitCommandList(IDirectCommandList& CommandList, CommandListExecutionHint Hint, CommandSubmissionSync Sync) = 0;
		// Can be called with an empty span, to just use synchronization operations
		[[nodiscard]] virtual Earendil::EmptyResult<std::string> SubmitCommandLists(std::span<IDirectCommandList*> CommandLists, CommandListExecutionHint Hint, CommandSubmissionSync Sync) = 0;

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