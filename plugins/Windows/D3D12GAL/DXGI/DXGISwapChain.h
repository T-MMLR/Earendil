#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_DXGI_SWAP_CHAIN_H
#define EARENDIL_PLUGINS_D3D12_GAL_DXGI_SWAP_CHAIN_H

#include <graphics/ISwapChain.h> // ISwapChain

#include <dxgi.h> // IDXGISwapChain

#include <wrl/client.h> // ComPtr


namespace Earendil::D3D12GAL
{
	class DXGISwapChain final : public Earendil::Graphics::ISwapChain
	{
	public:
		explicit DXGISwapChain(Microsoft::WRL::ComPtr<IDXGISwapChain> SwapChain);

		// Inherited via ISwapChain
		void SetFullScreenState(Earendil::Graphics::ScreenMode FullScreenMode, std::shared_ptr<Earendil::Graphics::IGraphicsOutputDevice> TargetDevice) override;
		[[nodiscard]] Earendil::Graphics::ScreenMode GetFullScreenState() const override;
		[[nodiscard]] std::weak_ptr<Earendil::Graphics::IGraphicsOutputDevice> GetCurrentMajorOutputDevice() const override;
		[[nodiscard]] std::size_t GetPresentCount() const override;
		void SetMonitorRotation(Earendil::Graphics::MonitorRotation NewRotation) override;
		[[nodiscard]] Earendil::Graphics::MonitorRotation GetMonitorRotation() override;
		[[nodiscard]] std::size_t GetBackbufferIndex() const override;
		[[nodiscard]] Earendil::App::WindowHandle GetAssociatedWindow() const override;
		void ResizeSwapChain(const Earendil::Graphics::SwapChainBufferSettings& NewSettings) override;


		[[nodiscard]] Microsoft::WRL::ComPtr<IDXGISwapChain> GetDXGISwapChain() const;

	private:
		Microsoft::WRL::ComPtr<IDXGISwapChain> SwapChain{ nullptr };

		
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_DXGI_SWAP_CHAIN_H