#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_GRAPHICS_LOGICAL_DEVICE_H
#define EARENDIL_PLUGINS_D3D12_GAL_GRAPHICS_LOGICAL_DEVICE_H

#include <graphics/IGraphicsLogicalDevice.h>


#include <common/IncludeBeforeWindowsHeaders.h>

#include "resources/D3D12Resourcetypes.h" // D3D12Resourcetypes
#include "D3D12Queue.h" // D3D12Queue

#include <wrl.h> // ComPtr
#include <directx/d3dx12.h> // ID3D12Device
#include <memory> // std::unique_ptr
#include <type_traits> // std::is_same_v


namespace Earendil::D3D12GAL
{
	// Forward declaration
	class DXGIGraphicsDevice;

	class D3D12GraphicsLogicalDevice final : public Earendil::Graphics::IGraphicsLogicalDevice
	{
	public:
		explicit D3D12GraphicsLogicalDevice(Microsoft::WRL::ComPtr<ID3D12Device> D3D12Device, DXGIGraphicsDevice& GraphicsDevice);
		// Called before member variable destructors : ensures that ResourceManagerInstance frees all the remaining resources, and then frees the member ResourcesRegisterRAII owning the memory allocator
		~D3D12GraphicsLogicalDevice() override;

		// Inherited via IGraphicsLogicalDevice
		[[nodiscard]] Earendil::Graphics::IGraphicsDevice& GetUnderlyingGraphicsDevice() const override;
		[[nodiscard]] std::shared_ptr<Earendil::Graphics::ICommandEncoder> CreateCommandAllocator(Earendil::Graphics::CommandExecutionLaneType Lane, Earendil::Graphics::CommandListType Type) const override;
		[[nodiscard]] std::unique_ptr<Earendil::Graphics::ICommandList> CreateCommandList(Earendil::Graphics::CommandExecutionLaneType Lane, Earendil::Graphics::CommandListType Type, Earendil::Graphics::CommandListExecutionHint Execution, Earendil::Graphics::ICommandEncoder& Allocator) override;
		void SubmitCommandList(Earendil::Graphics::IDirectCommandList& CommandList) override;

		[[nodiscard]] Microsoft::WRL::ComPtr<ID3D12Device> GetD3D12Device() const;
		[[nodiscard]] Earendil::D3D12GAL::D3D12Queue& GetCopyQueue() const;
		[[nodiscard]] Earendil::D3D12GAL::D3D12Queue& GetComputeQueue() const;
		[[nodiscard]] Earendil::D3D12GAL::D3D12Queue& GetDirectQueue() const;
		[[nodiscard]] Earendil::D3D12GAL::D3D12Queue& GetQueue(Earendil::Graphics::CommandExecutionLaneType Type) const;
		bool SupportsMultisampleDesc(Earendil::Graphics::ResourceFormat& Format, Earendil::Graphics::MultisampleDesc &Desc) override;
		std::optional<std::uint32_t> GetMaxSupportedMultisampleQuality(Earendil::Graphics::ResourceFormat& Format, std::uint32_t SamplesCount) override;
		[[nodiscard]] bool DebugRemoveDevice() override;

		// Implementation specific
		[[nodiscard]] Earendil::D3D12GAL::Resources::D3D12ResourceTypes& GetResourcesAllocator();
		[[nodiscard]] const Earendil::D3D12GAL::Resources::D3D12ResourceTypes& GetResourcesAllocator() const;

		void LogDebugStoredMessages() const;

	private:
		static void HandleD3D12Message(::D3D12_MESSAGE_CATEGORY Category, ::D3D12_MESSAGE_SEVERITY Severity, ::D3D12_MESSAGE_ID ID, ::LPCSTR Description, void *Context);
		static_assert(std::is_same_v<decltype(&HandleD3D12Message), ::D3D12MessageFunc>);

	private:
		/**
		 * The underlying D3D12 device.
		 */
		Microsoft::WRL::ComPtr<ID3D12Device> D3D12Device{ nullptr };
		/**
		 * @brief The IGraphicsDevice that created this logical device.
		 */
		DXGIGraphicsDevice& GraphicsDevice;

		// Each logical device should own its set of queue of each type
		std::unique_ptr<Earendil::D3D12GAL::D3D12Queue> CopyQueue{ nullptr };
		std::unique_ptr<Earendil::D3D12GAL::D3D12Queue> ComputeQueue{ nullptr };
		std::unique_ptr<Earendil::D3D12GAL::D3D12Queue> DirectQueue{ nullptr };
		// Handles registering D3D12 resources and unregistering them upon deletion
		// When destroyed, it gets destroyed before the base class's ResourceManager member, leading to an error :
		// The D3D12MemoryAllocator instance will be destroyed before ResourceManager can even release the memory
		Earendil::D3D12GAL::Resources::D3D12ResourceTypes ResourcesRegisterRAII;
#if defined(EARENDIL_DEBUG)
		/**
		 * 0 indicates that the callback wasn't registered.
		 */
		::DWORD DebugMessageCallbackCookie{ 0 };
#endif
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_GRAPHICS_LOGICAL_DEVICE_H