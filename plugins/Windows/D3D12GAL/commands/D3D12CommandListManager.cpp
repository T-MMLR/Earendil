#include "D3D12CommandListManager.h"

#include <common/Asserts.h> // ASSERT_N_EQUAL

using namespace Earendil::D3D12GAL;

D3D12CommandListManager::PooledPointer<D3D12CommandBufferAllocator> D3D12CommandListManager::AcquireAllocator(const D3D12Queue& Queue)
{
	auto release_lambda{
		[this](D3D12CommandBufferAllocator *Allocator) {
			this->ReleaseAllocator(Allocator);
		}
	};
	
	if (AllocatorPool.empty())
	{
		return PooledPointer<D3D12CommandBufferAllocator>(std::make_unique<D3D12CommandBufferAllocator>(*D3D12Device.Get(), Queue).release(), release_lambda);
	}

	// .front() queries the front of the queue, as a reference, without removing the element
	// .release() makes the std::unique_ptr point to nullptr, and return the previous pointed-to pointer without deleting it
	auto pooled_ptr{ PooledPointer<D3D12CommandBufferAllocator>(AllocatorPool.front().release(), release_lambda) };
	AllocatorPool.pop();

	return pooled_ptr;
}

void D3D12CommandListManager::ReleaseAllocator(D3D12CommandBufferAllocator *Allocator)
{
	ASSERT_N_EQUAL(Allocator, nullptr);

	Allocator->Reset();

	AllocatorPool.emplace(std::unique_ptr<D3D12CommandBufferAllocator>(Allocator));
}
