#include "D3D12GraphicsLogicalDevice.h"

#include <common/Asserts.h> // ASSERT_N_EQUAL
#include "DXGI/DXGIGraphicsDevice.h" // DXGIGraphicsDevice

Earendil::D3D12GAL::D3D12GraphicsLogicalDevice::D3D12GraphicsLogicalDevice(Microsoft::WRL::ComPtr<ID3D12Device> D3D12Device, DXGIGraphicsDevice &GraphicsDevice) : D3D12Device{ D3D12Device }, GraphicsDevice{ GraphicsDevice }
{
	ASSERT_N_EQUAL(D3D12Device, nullptr);

	this->CopyQueue = std::make_unique<Earendil::D3D12GAL::D3D12Queue>(D3D12QueueType::COPY, *this);
	this->ComputeQueue = std::make_unique<Earendil::D3D12GAL::D3D12Queue>(D3D12QueueType::COMPUTE, *this);
	this->DirectQueue = std::make_unique<Earendil::D3D12GAL::D3D12Queue>(D3D12QueueType::DIRECT, *this);
}

Earendil::Graphics::IGraphicsDevice &Earendil::D3D12GAL::D3D12GraphicsLogicalDevice::GetUnderlyingGraphicsDevice() const
{
	return GraphicsDevice;
}

Microsoft::WRL::ComPtr<ID3D12Device> Earendil::D3D12GAL::D3D12GraphicsLogicalDevice::GetD3D12Device() const
{
	return D3D12Device;
}

Earendil::D3D12GAL::D3D12Queue& Earendil::D3D12GAL::D3D12GraphicsLogicalDevice::GetCopyQueue() const
{
	return *CopyQueue.get();
}

Earendil::D3D12GAL::D3D12Queue& Earendil::D3D12GAL::D3D12GraphicsLogicalDevice::GetComputeQueue() const
{
	return *ComputeQueue.get();
}

Earendil::D3D12GAL::D3D12Queue& Earendil::D3D12GAL::D3D12GraphicsLogicalDevice::GetDirectQueue() const
{
	return *DirectQueue.get();
}

Earendil::D3D12GAL::D3D12Queue& Earendil::D3D12GAL::D3D12GraphicsLogicalDevice::GetQueue(Earendil::D3D12GAL::D3D12QueueType Type) const
{
	switch (Type)
	{
	case D3D12QueueType::COPY:
		return GetCopyQueue();
	case D3D12QueueType::COMPUTE:
		return GetComputeQueue();
	case D3D12QueueType::DIRECT:
		return GetDirectQueue();
	default:
		UNREACHEABLE();
	}
}
