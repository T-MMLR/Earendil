# Types of resources

In D3D12, resources types are defined by the enum `D3D12_RESOURCE_DIMENSION` :
- D3D12_RESOURCE_DIMENSION_UNKNOWN (not exactly clear if it is actually valid to create a resource with that dimension).
- D3D12_RESOURCE_DIMENSION_BUFFER
- D3D12_RESOURCE_DIMENSION_TEXTURE1D
- D3D12_RESOURCE_DIMENSION_TEXTURE2D
- D3D12_RESOURCE_DIMENSION_TEXTURE3D

Which is used in `D3D12_RESOURCE_DESC` (or `CD3DX12_RESOURCE_DESC`) when creating a resource.

Descriptors, PSOs, root signatures and command lists are not considered resources in D3D12.
A raytracing acceleration structure (BLAS or TLAS) is just a UAV buffer (D3D12_RESOURCE_DIMENSION_BUFFER).
Raytracing Opacity Micro Maps (DXR Tier 1.2) are actually "meshes" (buffers).

__Note__ : cube textures are created using dimension D3D12_RESOURCE_DIMENSION_TEXTURE2D.

# Allocation hints

Since each graphics API has its own way of managing memory and heaps, we don't want to expose too many technical details in the wrapper.
Instead, each backend will handle memory allocation using their own strategy (in our case, using D3D12MemoryAllocator and VulkanMemoryAllocator from AMD) :
- We just provide some hint enums, to request the resource to be allocated in the most performant memory area available based on the wanted usage

See `VmaAllocationCreateInfo` :
- Provides required and preferred (optional) flags (type `VkMemoryPropertyFlags`)
- Exposes `VmaMemoryUsage` hint (VMA_MEMORY_USAGE_AUTO, VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE, VMA_MEMORY_USAGE_AUTO_PREFER_HOST)