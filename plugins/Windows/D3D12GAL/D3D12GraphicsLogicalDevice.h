#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_GRAPHICS_LOGICAL_DEVICE_H
#define EARENDIL_PLUGINS_D3D12_GAL_GRAPHICS_LOGICAL_DEVICE_H

#include <graphics/IGraphicsLogicalDevice.h>

#include <wrl.h> // ComPtr
#include <directx/d3dx12.h> // ID3D12Device


namespace Earendil::D3D12GAL
{
	class DXGIGraphicsDevice;

	class D3D12GraphicsLogicalDevice final : public Earendil::Graphics::IGraphicsLogicalDevice
	{
	public:
		explicit D3D12GraphicsLogicalDevice(Microsoft::WRL::ComPtr<ID3D12Device> D3D12Device, DXGIGraphicsDevice &GraphicsDevice);

		// Inherited via IGraphicsLogicalDevice
		Earendil::Graphics::IGraphicsDevice& GetUnderlyingGraphicsDevice() const override;

		[[nodiscard]] Microsoft::WRL::ComPtr<ID3D12Device> GetD3D12Device() const;
	private:
		Microsoft::WRL::ComPtr<ID3D12Device> D3D12Device{ nullptr };
		DXGIGraphicsDevice& GraphicsDevice;
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_GRAPHICS_LOGICAL_DEVICE_H