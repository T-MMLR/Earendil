#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_DXGI_SWAP_CHAIN_H
#define EARENDIL_PLUGINS_D3D12_GAL_DXGI_SWAP_CHAIN_H

#include <graphics/ISwapChain.h> // ISwapChain
#include <common/Result.h> // Result
#include <graphics/resources/ResourceCreationDesc.h> // ResourceHandle

#include <vector> // std::vector

#include <common/IncludeBeforeWindowsHeaders.h>

#include <wrl/client.h> // ComPtr

#include "DXGIVersion.h" // IDXGISwapChain,DXGI_SWAP_CHAIN_DESC1
#include <directx/d3d12.h> // ID3D12Resource


namespace Earendil::D3D12GAL
{
	class D3D12GraphicsLogicalDevice;

	/**
	 * @brief The backbuffers (obtained with IDXGISwapChain::GetBuffer) never change during the lifetime of the swapchain, except :
	 * - After ResizeBuffers
	 * - After ResizeTargets
	 * 
	 * In these cases, all the outstanding references must be released.
	 * 
	 * This is handled in InitializeBackBufferResources, which is called during swapchain creation and those two cases above.
	 */
	class DXGISwapChain final : public Earendil::Graphics::ISwapChain
	{
	public:
		explicit DXGISwapChain(Earendil::D3D12GAL::D3D12GraphicsLogicalDevice& Owner, const Earendil::Graphics::SwapChainCreationSettings& Settings);
		~DXGISwapChain() override;

		// Inherited via ISwapChain
		void SetFullScreenState(Earendil::Graphics::ScreenMode FullScreenMode, std::shared_ptr<Earendil::Graphics::IGraphicsOutputDevice> TargetDevice) override;
		[[nodiscard]] Earendil::Graphics::ScreenMode GetFullScreenState() const override;
		[[nodiscard]] Earendil::Graphics::IGraphicsOutputDevice* GetCurrentMajorOutputDevice() const override;
		Earendil::Graphics::IGraphicsOutputDevice* GetCurrentRestrictedOutput() const override;
		void Present() override;
		[[nodiscard]] std::size_t GetPresentCount() const override;
		bool IsRotationSupported() const override;
		void SetRotation(Earendil::Graphics::MonitorRotation NewRotation) override;
		[[nodiscard]] Earendil::Graphics::MonitorRotation GetRotation() override;
		[[nodiscard]] std::size_t GetBackbufferIndex() const override;
		[[nodiscard]] Earendil::Graphics::WindowHandle GetAssociatedWindow() const override;
		/**
		 * Resizes the backbuffer. The front buffer resizing is handled by DXGI.
		 * Call this when reacting to WM_SIZE message.
		 * This calls IDXGISwapChain::ResizeBuffers.
		 * This calls InitializeBackBufferResources.
		 * @param NewSettings 
		 */
		void ResizeSwapChain(const Earendil::Graphics::SwapChainBufferSettings& NewSettings) override;
		void SetBufferCount(std::size_t NewBufferCount) override;
		[[nodiscard]] std::size_t GetBufferCount() const override;
		[[nodiscard]] Earendil::Graphics::Resources::ResourceHandle GetBuffer(std::size_t BufferIndex) const override;
		void SetBufferFormat(Earendil::Graphics::ResourceFormat NewBufferFormat) override;
		[[nodiscard]] Earendil::Graphics::ResourceFormat GetBufferFormat() const override;

		void SetMaxQueuedFramesLimit(std::size_t MaxFrames) override;
		void ResetMaxQueuedFramesLimitToDefault() override;
		[[nodiscard]] std::size_t GetMaxQueuedFramesLimit() const override;
		void SetLowestLatencyMaxQueuedFramesLimit() override;
		void WaitBlockingOnLastPresentFinished() override;


		// DXGI specific queries
		[[nodiscard]] Microsoft::WRL::ComPtr<IDXGISwapChain> GetDXGISwapChain() const;
		[[nodiscard]] Microsoft::WRL::ComPtr<IDXGIOutput> GetDXGIRestrictedOutput() const;
		[[nodiscard]] Microsoft::WRL::ComPtr<IDXGIOutput> GetDXGIRestrictedOutputFromCreationSettings() const;

	private:
		Earendil::Graphics::SwapChainCreationSettings GetCompatibleCreationSettings(const Earendil::Graphics::SwapChainCreationSettings& Settings) const;
		void InitializeSwapChain(const Earendil::Graphics::SwapChainCreationSettings& Settings);
		void DeinitializeSwapChain();
		void InitializeBackBufferResources();
		void DeinitializeBackBufferResources();

		void SetScreenStateWindowed(std::size_t Width, std::size_t Height);
		// Windowed to fullscreen
		void SetScreenStateFullscreenExclusive();
		void SetScreenStateFullscreenWindowed();
		[[nodiscard]] bool CanSwitchFullscreenWindowed() const;

		/**
		 * Is overlay/composition swapchain created with CreateSwapChainForComposition (DXGI1.2).
		 */
		[[nodiscard]] bool IsOverlaySwapchain() const;

#if DXGI_MAX_VERSION >= 2
		Earendil::Result<DXGI_SWAP_CHAIN_DESC1, std::string> GetSwapChainDesc_1() const;
		Earendil::Result< DXGI_SWAP_CHAIN_FULLSCREEN_DESC, std::string> GetSwapChainFullScreenDesc() const;
#endif
		Earendil::Result<DXGI_SWAP_CHAIN_DESC, std::string> GetSwapChainDesc() const;

	private:
		Microsoft::WRL::ComPtr<IDXGISwapChain> SwapChain{ nullptr };
		Earendil::Graphics::SwapChainCreationSettings CurrentCreationSettings;
		Earendil::D3D12GAL::D3D12GraphicsLogicalDevice& Owner;

		std::vector<Earendil::Graphics::Resources::ResourceHandle> BackBuffersResourceHandles;
		std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> BackBuffers;
		std::size_t CurrentBackBufferIndex{ 0 };
		std::size_t PresentCount{ 0 };
		// Cached version of the DXGI_SWAP_CHAIN_FLAG values used when creating the swapchain. Set by InitializeSwapChain
		::UINT SwapChainFlagsDXGI{ 0 };
#if DXGI_MAX_VERSION >= 3
		::HANDLE WaitableHandle{ INVALID_HANDLE_VALUE };
#endif		
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_DXGI_SWAP_CHAIN_H