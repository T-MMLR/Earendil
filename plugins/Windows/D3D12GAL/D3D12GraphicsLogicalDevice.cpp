#include "D3D12GraphicsLogicalDevice.h"

#include <common/Asserts.h> // ASSERT_N_EQUAL
#include "DXGI/DXGIGraphicsDevice.h" // DXGIGraphicsDevice

Earendil::D3D12GAL::D3D12GraphicsLogicalDevice::D3D12GraphicsLogicalDevice(Microsoft::WRL::ComPtr<ID3D12Device> D3D12Device, DXGIGraphicsDevice &GraphicsDevice) : D3D12Device{ D3D12Device }, GraphicsDevice{ GraphicsDevice }
{
	ASSERT_N_EQUAL(D3D12Device, nullptr);
}

Earendil::Graphics::IGraphicsDevice &Earendil::D3D12GAL::D3D12GraphicsLogicalDevice::GetUnderlyingGraphicsDevice() const
{
	return GraphicsDevice;
}

Microsoft::WRL::ComPtr<ID3D12Device> Earendil::D3D12GAL::D3D12GraphicsLogicalDevice::GetD3D12Device() const
{
	return D3D12Device;
}
