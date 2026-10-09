# Types of resources

In D3D12, resources types are defined by the enum `D3D12_RESOURCE_DIMENSION` :
- D3D12_RESOURCE_DIMENSION_UNKNOWN (not exactly clear if it is actually valid to create a resource with that dimension).
- D3D12_RESOURCE_DIMENSION_BUFFER (index buffer, vertex buffer, stream out buffer, constant buffer, uniform buffer, UAV buffer, raytracing acceleration structure scratch buffer)
- D3D12_RESOURCE_DIMENSION_TEXTURE1D
- D3D12_RESOURCE_DIMENSION_TEXTURE2D
- D3D12_RESOURCE_DIMENSION_TEXTURE3D

Which is used in `D3D12_RESOURCE_DESC` (or `CD3DX12_RESOURCE_DESC`) when creating a resource.

__Note__ : cube textures are created using dimension D3D12_RESOURCE_DIMENSION_TEXTURE2D.

Most of the time, we'll only make the distinction between buffers and textures because they are fundamentally different in features. Texture1D can also be simpler to handle, due to having only one row (no notion of a row pitch during copy or initialization).

Descriptors, PSOs, root signatures and command lists are not considered resources in D3D12.
A raytracing acceleration structure (BLAS or TLAS, or any extension like CLAS) is just a UAV buffer (D3D12_RESOURCE_DIMENSION_BUFFER).
Raytracing Opacity Micro Maps (DXR Tier 1.2) are actually "meshes" (vertex and index buffers).


# Allocation hints

Since each graphics API has its own way of managing memory and heaps, we don't want to expose too many technical details in the wrapper.
Instead, each backend will handle memory allocation using their own strategy (in our case, using D3D12MemoryAllocator and VulkanMemoryAllocator from AMD) :
- We just provide some hint enums, to request the resource to be allocated in the most performant memory area available based on the wanted usage

See `VmaAllocationCreateInfo` :
- Provides required and preferred (optional) flags (type `VkMemoryPropertyFlags`)
- Exposes `VmaMemoryUsage` hint (VMA_MEMORY_USAGE_AUTO, VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE, VMA_MEMORY_USAGE_AUTO_PREFER_HOST)

# PCI and Base Address Register

**Note : in many resources online (including D3D12 documentation), the term "Frame Buffer" is used to describe all discrete GPU VRAM, not just the actual image framebuffer. This is also called "VRAM Aperture".**

The Peripheral Component Interconnect (PCI) family of protocols (PCI, PCI-Express) provides an automatic configuration (plug an play) feature, through the "PCI configuration space" standard.

A single physical device can provide up to 8 independent "functions" (= logically separated features). Each is identified with :
- an 8 bits PCI bus number
- a 5 bits device number
- a 3 bits function number

Function 0 must at least be provided by a device.

*Note : on Windows, you can open the Device Manager (devmgmt.msc). From the tool bar select View > Devices by connection, and explore your devices. My NVIDIA GPU is plugged in physical PCI-Express port A and provides two functions : GPU and audio card.*

Each PCI device "function" has a 256 bytes configuration space made of registers that device drivers and operating systems write to. For PCI-Express (PCIe), it is called "extended configuration space" and has a size of 4096 bytes.

The PCI configuration space contains :
- Vendor ID and Device ID registers (for the system to read and identify the device type). Vendor IDs are attributed by PCI-SIG. See [here](https://pcisig.com/membership/member-companies) for a list of vendor IDs.
- Subsystem Vendor ID and Subsystem ID (actual makers of the card, like Asus or MSI)
- The command bitmask register which can be used to turn off the device

![PCI configuration space](https://upload.wikimedia.org/wikipedia/commons/thumb/c/ca/Pci-config-space.svg/330px-Pci-config-space.svg.png?)

Remember that a configuration space is for one device function, there can be 8 of them !

Among these is the set of *B*ase *A*ddress *R*egisters (also abbreviated as BAR(s)).
These must be set by the BIOS/OS/device driver (as their default value after a reset is unassigned), in order to communicate with the device (I/O or any kind of control, command operation).
Each BAR is used to configure the mapping to a much larger region of memory, giving the CPU access to it. The MMU can map this to the CPU virtual memory space afterwards (MMIO).
-> Data can now be memcpy'ied to this MMIO region of RAM

Each BAR is 32 bits wide. From the diagram above, we can see that there are only 6 BAR. This is an arbitrary choice, to allow each device to provide 6 configurable communication "slots" per device function. They can be set as inactive/unassigned (value of 0) if unused.
For 64 bits communication, it requires using two contiguous 32 bits BAR.

The first bit of a BAR (LSB) determines the type of mapping :
- 0 = Memory accesses
- 1 = I/O (deprecated)

A 32 bit's "Memory" BAR layout is :
- LSB : 0
- Bits 1-2 : defines the base address memory range (0 = 32 bits, 2 = 64 bits, 1 = reserved for old 16 bits mode)
- Bit 3 : prefetchable flag
- The rest is for the base address (which needs to be aligned to 16 bytes = 2^4)

For "I/O" BAR :
- LSB : 1
- Bit 1 : reserved
- The rest (27 bits) is for the base address (4 bytes aligned)

When reading a base address from a BAR, just mask out the first 4 bits (nibble) :
- 32 bits address = `BAR & 0xFFFFFFF0`
- 64 bits address = `(BAR[x] & 0xFFFFFFF0) | ((BAR[x + 1] & 0xFFFFFFFF) << 32)`

Using a 32 bits bar, gives :
- (2^28 - 1) * 16 = 4 GiB - 16B
- It allows to address a < 4GiB space

A 64 bits BAR gives access to mapping to physical memory above the 4 GiB address.


By sending the device all 1s in the base address, it returns the available width of that region :
- It is always a power of two
- Setting BAR returns the same value, with lower bits zeroed out where the address range can be used to read
- Invert (binary not) and add 1, you get a single bit giving you the region width in bytes
- OR : find lowest bit set to 1, size is 2^bit power
- Always ignore the lowest 4 bits

Usually, BAR regions are 256MB. GPUs sometimes expose their framebuffer using a BAR mapped region (in which case 256MB might not be enough to access the full image).
A GPU BAR region is common and shared between all processes, making its use dangerous and limited : the programs need careful synchronization to avoid writing over another process's data in BAR memory.

Documentation on Intel PCI-Express BAR (64 bits) : https://edc.intel.com/content/www/us/en/design/publications/14th-generation-core-processors-cfg-and-mem-registers/pciexbar-base-address-register-pciexbar-0-0-0-pci-offset-60/



Source : https://wiki.osdev.org/PCI
Source : https://stackoverflow.com/questions/30190050/what-is-the-base-address-register-bar-in-pcie
Source : https://en.wikipedia.org/wiki/PCI_configuration_space
Source : https://stackoverflow.com/questions/19006632/how-is-a-pci-pcie-bar-size-determined
Source : https://vlsitrainers.com/pcie-base-address-registers-bars/


# Resizeable BAR (ReBAR)

64 bits BAR doesn't imply that the available mapped region is larger than with 32 bits BAR, only that the base address can point to higher physical addresses.

Resizeable BAR (ReBAR) is a modern CPU feature to allow the BAR mapped region width to go above the usual limits. The OS can now negotiate the BAR mapped region size/width.

This is what allows large amounts of CPU-visible VRAM for uploading resources.

ReBAR is part of the PCI-Express Gen 2 specification, which is quite old now ! GPU and CPU manufacturers just never bothered to make a use of it and the D3D API wouldn't even allow accessing it.

Starting with NVIDIA RTX 3000 series (Ampere), NVIDIA GPUs come with ReBAR support, but it also needs to be supported by the CPU and motherboard chipset.

Chipsets needed for ReBAR with NVIDIA GPU :
- Intel 10th generation Z490, H470, B460 and H410
- Intel 11th generation and above
- AMD 400 series and above

Finally, it is sometimes disabled by default in the BIOS/UEFI settings.
WDDM version 2.0 makes it available on Windows for graphics drivers and D3D12 optionally : they are called "GPU Upload Heaps" (which are not the same as the usual "Upload Heaps", on the CPU).
WDDM 2.0 handles synchronizing acceses to ReBAR for multiple processes.

For Vulkan, it corresponds to the combination of `VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT` and `VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT`.


On non-UMA architecture, you can exploit this to only create **GPU upload heaps** (new type of heap) instead of the combination of staging upload heap (in CPU RAM for non-UMA systems) and default heaps (in GPU VRAM for non-UMA systems), saving a lot of copy operations.
On UMA architecture, memory is already shared, GPU upload heaps are nothing particular !

![Regular way of uploading resources from CPU to GPU through a staging/intermediate buffer](https://gpuopen.com/images/GPUOpen_GPU_Upload_Heaps_diagram_1.CVhbs-B9.png)

Shaders could also read from upload hepas directly but this is a PCI-Express read from CPU memory, which is slow :
![Alternative, slower way without a staging upload buffer](https://gpuopen.com/images/GPUOpen_GPU_Upload_Heaps_diagram_2.BvIdT4fl.png)

See : https://learn.microsoft.com/en-us/windows/win32/direct3d12/default-texture-mapping

It also has vendor-specific names :
- Smart Access Memory / SAM (AMD)
- Clever Access Memory / CAM (ASRock)

Source : https://microsoft.github.io/DirectX-Specs/d3d/D3D12GPUUploadHeaps.html
Source : https://www.nvidia.com/en-us/geforce/news/geforce-rtx-30-series-resizable-bar-support/

# D3D12 query for ReBAR support

D3D doesn't expose directly a way to write to CPU visible BAR memory (256MB), but recent versions of the Agility SDK enables the developer to use ReBAR.

Agility SDK version 1.710.0-preview gives access through D3D12 in developper mode to ReBAR through the new memory heap type `D3D12_HEAP_TYPE_GPU_UPLOAD` (which is not the same as `D3D12_HEAP_TYPE_UPLOAD`, located in CPU RAM).
-> [dGPU/non UMA] **If using a custom heap type : `D3D12_HEAP_TYPE_GPU_UPLOAD` = `D3D12_CPU_PAGE_PROPERTY_WRITE_COMBINE` + `D3D12_MEMORY_POOL_L1`**
-> [iGPU/UMA] **If using a custom heap type : `D3D12_HEAP_TYPE_GPU_UPLOAD` = `D3D12_CPU_PAGE_PROPERTY_WRITE_COMBINE` or `D3D12_CPU_PAGE_PROPERTY_WRITE_BACK` + `D3D12_MEMORY_POOL_L0`**
-> You can always query for properties using `GetCustomHeapProperties`
In released Agility SDK 1.613.0 it is available outside of developer mode.

However, this feature must be queried :

```c++
D3D12_FEATURE_DATA_D3D12_OPTIONS16 options16 = {};
bool GPUUploadHeapSupported = false;
if(SUCCEEDED(pDevice->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS16, &options16, sizeof(options16))))
{
    GPUUploadHeapSupported = options16.GPUUploadHeapSupported;
}
```

or, if using *d3dx12.h* :

```c++
bool GPUUploadHeapSupported = false;
// Uses stdlib, so if it isn't available, this will be defined 
#ifndef D3DX12_NO_CHECK_FEATURE_SUPPORT_CLASS
	CD3DX12FeatureSupport FeatureSupport;
	FeatureSupport.Init(D3D12Device.Get());
	
	GPUUploadHeapSupported = FeatureSupport.GPUUploadHeapSupported();
#endif
```

You can then query the amount of VRAM available to CPU using `IDXGIAdapter3::QueryVideoMemoryInfo` and `DXGI_MEMORY_SEGMENT_GROUP_LOCAL` (also knonw as L1 memory).

# Writing to GPU memory

For texture subresources, each must be aligned to a multiple of `D3D12_TEXTURE_DATA_PITCH_ALIGNMENT` (256 bytes) and the starting offset of each subresource must be aligned to a multiple of `D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT` (512 bytes) unless `D3D12_FEATURE_DATA_D3D12_OPTIONS13::UnrestrictedBufferTextureCopyPitchSupported` is true on the system.

`ID3D12Resource::Map` :
- Gets a **CPU pointer** to a subresource of an existing resource, = "maps the resource to a CPU accessble virtual adress range"
- Calling Map multiple times is supported, but an internal counter is incremented, meaning Unmap has to be called the exact same number of time. Only the last call to Unmap deallocates the CPU virtual address range
- **The pointer can sometimes be used like a regular pointer (write, memset), or, depending on the texture layout, only for use with `ID3D12Resource::WriteToSubresource` or `ID3D12Resource::ReadFromSubresource`**
- If resource `D3D12_TEXTURE_LAYOUT_UNKNOWN` : can't use the pointer for direct C++ access, must use `ID3D12Resource::WriteToSubresource` or `ID3D12Resource::ReadFromSubresource`
- If resource `D3D12_TEXTURE_LAYOUT_STANDARD_SWIZZLE` : can use the pointer for direct C++ access or WriteToSubresource/ReadFromSubresource. Worse performance than `D3D12_TEXTURE_LAYOUT_UNKNOWN` because the memory gets "unswizzled" during transfer
- Do it for upload resources only (on non-UMA systems)

Map/Unmap uses write combining :
- Writes skip writing to CPU cache and are buffered/enqueued by the OS and merged ina write-combing buffer before getting sent in bulk to the GPU
- Weak ordering !
- https://en.wikipedia.org/wiki/Write_combining
- In D3D12, we can keep the upload resource mapped as long as we want, without any incurred performance penalty.
- No need to Unmap before destroying the resource, the mapping is destroyed along with it
- Map/Unmap aren't generally performance intensive, the writes are (and the reads also, if using WRITE_COMBINE).

`ID3D12Resource::WriteToSubresource` :
- It first needs to be mapped with `Map` to write from CPU to resource memory.
- No need for a command buffer, and can be done even for textures in all layout/swizzle types.
- Takes a subresource index (single subresource), a box area for the subresource region, and a source data pointer + row pitch + depth pitch
- On UMA systems, this doesn't copy anything to an intermediate region of memory and peforms the write directly, allowing for maximum performance !! Achieve the theoretical maximum by performing several calls to `WriteToSubresource` in a loop, copying the exact cache size amount of data every time.
- On non-UMA systems (dedicated GPU) are inefficient : use GPU upload heaps if available (ReBAR)
- There is a reciprocal `ID3D12Resource::ReadFromSubresource`, useful for analyzing texture memory content in non `D3D12_TEXTURE_LAYOUT_ROW_MAJOR` (linear) layout
- Use Map in conjunction with `WriteToSubresource` followed by Unmap.
- No equivalent on Vulkan ?

Even if D3D12_FEATURE_DATA_ARCHITECTURE::UMA is true on a platform, doesn't mean that the CPU caches are available and made visible to GPU accessible memory.
If D3D12_FEATURE_DATA_ARCHITECTURE::CacheCoherentUMA is true on the platform :
- Don't bother with `D3D12_HEAP_TYPE_UPLOAD` and `D3D12_HEAP_TYPE_READBACK`, just keep `D3D12_HEAP_TYPE_DEFAULT`, and perform raw writes
- The hardware handles synchronization automatically : if CPU/GPU modifies a chunk of data in the unified memory, the other one sees it !
- Rely on zero-copy optimizations (no longer needed to create an intermediate resource in a separate heap and perform a copy) and use Map/Unmap and `ID3D12Resource::WriteToSubresource` if needed
- Caches are unified between CPU and GPU, using write-back !

If CacheCoherentUMA is false but UMA is true :
- Your application can still benefit from having the 3 different distinct heap types, do the usual CPU upload heap resource -> COPY -> default GPU heap
- CPU Upload heaps are usually still write-combined, like in a non-UMA architecture


`ID3D12GraphicsCommandList::CopyTextureRegion` :
- Copies between two **resources** (no raw pointer from arbitrary CPU memory like with `WriteToSubresource`), optionally within a subregion
- Command, executes after submitting to a queue, unpredictable order except if using synchronization primitives (barriers)
- The copy is performed **on the GPU**, both source and destination need to be GPU accessible
- The source and destination must be different subresources (but can be from the same resource)
- The source and destination must have compatible formats (only change in value type DXGI_FORMAT_R8G8B8A8_UNORM <=> DXGI_FORMAT_R8G8B8A8_SINT)
- Depth/stencil attachment and MSAA render targets subresources must be copied entirely (no subregion)
- There is an equivalent `ID3D12GraphicsCommandList::CopyBufferRegion` for buffers

`ID3D12GraphicsCommandList::CopyResource` :
- Copies between entire resources
- Command, executes after submitting to a queue, unpredictable order except if using synchronization primitives (barriers)
- The copy is performed **on the GPU**, both source and destination need to be GPU accessible
- Must be different resources of the same type, same size, same dimensions, compatible formats (see [Reinterpret Copy](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12graphicscommandlist-copyresource#reinterpret-copy))
- **Must not be currently mapped to CPU** (as it would be unpredictable for the CPU to write to the resource while it gets copied or written to by CopyResource)
- The GPU tries to treat and schedule this command to minimize latency and stalls, sometimes it is even entirely performed asynchronously

Using a GPU upload heap (D3D12) or `VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT` and `VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT` (Vulkan) :
- Usually the fastest way to upload data to the GPU, especially for small resources, but may vary per vendor !
- Makes a portion of memory (with fast GPU access) available for the CPU (usually dGPU VRAM or shared UMA memory, but the driver can fallback to system RAM)
- Usable on UMA and non-UMA (dedicated GPUs) systems

Always use :
- Transfer/copy queue (which may be your graphics/compyte queue too) and even dedicated DMA engine hardware (if available : TRANSFER/COPY only queue, but it may be limited and might need a costly queue family ownership transfer in Vulkan). Many applications just create a secondary graphics logical queue, that runs on the same queue family as the graphics one.
- For small resources **GPU Upload heap** (BAR 256MB or ReBAR), created with `D3D12_CPU_PAGE_PROPERTY_UNKNOWN` and `D3D12_MEMORY_POOL_UNKNOWN` (and let the driver choose the most appropriate values, or query from GetCustomHeapProperties)
- Set resource data in the GPU upload heap with Map/Unmap or `WriteToSubresource` for unknown layout/swizzle resources
To get maximum PCIe performance (lowest latency and highest bandwidth).
- See : https://docs.vulkan.org/tutorial/latest/Synchronization/Transfer_Queues_Streaming/02_non_blocking_uploads.html
- See : https://docs.vulkan.org/tutorial/latest/Synchronization/Pipeline_Barriers_Transitions/03_queue_family_ownership.html

If you can't, fallback to the usual :
- CPU upload heap on system RAM (write combine) with Map/`WriteToSubresource`/Unmap to a staging resource
- Then COPY command to a default heap on GPU VRAM to a resource with layout `D3D12_TEXTURE_LAYOUT_UNKNOWN` (most optimized)
- Don't do CPU reads from a CPU upload heap or any heap with memory property `D3D12_CPU_PAGE_PROPERTY_WRITE_COMBINE` because of slower access (causes a write combine flush) and weaker memory ordering
- On UMA systems, skip and just do a `WriteToSubresource`

Less optimized but simpler option :
- CPU upload heap on system RAM (write combine) with Map/`WriteToSubresource`/Unmap to a resource
- GPU descriptor (SRV) directly points to the resource, the shader will access it through slow, PCIe requests everytime

![Accessing a resource in system RAM from the GPU shader resource view directly](https://gpuopen.com/images/GPUOpen_GPU_Upload_Heaps_diagram_2.BvIdT4fl.png)

Non-UMA (dedicated GPU) :
| Heap Type                  | CPUPageProperty | MemoryPoolPreference | Description                                                                                           |
|----------------------------|-----------------|----------------------|-------------------------------------------------------------------------------------------------------|
| D3D12_HEAP_TYPE_UPLOAD     | WRITE_COMBINE   | L0                   | CPU upload heap, in CPU ram, write combine no don't read and write at the same time                   |
| D3D12_HEAP_TYPE_DEFAULT    | NOT_AVAILABLE   | L1 (VRAM)            | GPU heap, in VRAM, not CPU accessible                                                                 |
| D3D12_HEAP_TYPE_READBACK   | WRITE_BACK      | L0                   | CPU readback heap, write back = write to CPU cache                                                    |
| D3D12_HEAP_TYPE_GPU_UPLOAD | WRITE_COMBINE   | L1 (ReBar)           | MMIO : typically refers to VRAM, but can also be moved to system RAM under specific cicumstances (when replaying commands with Pix). Test if supported before using because D3D12 can still report these infos even if unsupported. |

UMA without CPU cache coherency with GPU :
| Heap Type                  | CPUPageProperty | MemoryPoolPreference | Description       |
|----------------------------|-----------------|----------------------|-------------------|
| D3D12_HEAP_TYPE_UPLOAD     | WRITE_COMBINE   | L0                   | UMA shared memory |
| D3D12_HEAP_TYPE_DEFAULT    | NOT_AVAILABLE   | L0                   | UMA shared memory |
| D3D12_HEAP_TYPE_READBACK   | WRITE_BACK      | L0                   | UMA shared memory |
| D3D12_HEAP_TYPE_GPU_UPLOAD | WRITE_COMBINE   | L0                   | UMA shared memory |

UMA with CPU cache coherency with GPU :
| Heap Type                  | CPUPageProperty  | MemoryPoolPreference | Description       |
|----------------------------|------------------|----------------------|-------------------|
| D3D12_HEAP_TYPE_UPLOAD     | WRITE_COMBINE    | L0                   | UMA shared memory |
| D3D12_HEAP_TYPE_DEFAULT    | NOT_AVAILABLE    | L0                   | UMA shared memory |
| D3D12_HEAP_TYPE_READBACK   | WRITE_BACK       | L0                   | UMA shared memory |
| D3D12_HEAP_TYPE_GPU_UPLOAD | **WRITE_BACK**   | L0                   | UMA shared memory |

Resources are allocated in a virtual address space, and we can get their GPU virtual address for referencing them.

Note, when using GPU upload heaps (if supported), the debugging tools might not always detect that the memory was written to :
- Check `D3D12_FEATURE_D3D12_OPTIONS17::ManualWriteTrackingResourceSupported`
- Add the heap creation flag `D3D12_HEAP_FLAG_TOOLS_USE_MANUAL_WRITE_TRACKING`
- QueryInterface on the D3D12Device for `ID3D12ManualWriteTrackingResource` and call `TrackWrite`
- Will manually inform attached debugging tools like Pix about each write

Source : https://microsoft.github.io/DirectX-Specs/d3d/D3D12GPUUploadHeaps.html
Source : https://learn.microsoft.com/en-us/windows/win32/direct3d12/default-texture-mapping
Source : https://learn.microsoft.com/en-us/windows/win32/direct3d12/upload-and-readback-of-texture-data
Source : https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ns-d3d12-d3d12_feature_data_architecture
Source : https://gpuopen.com/learn/using-d3d12-heap-type-gpu-upload/
Source : https://developer.nvidia.com/blog/optimizing-dx12-resource-uploads-to-the-gpu-using-gpu-upload-heaps/

# D3D12 memory residency

With virtual address spaces, the CPU can access an allocated area of memory that has been swapped to disk. This will result in a page fault, which the OS' kernel will intercept, see that the page exists in the swap file on disk, and map it to physical RAM.

However, when the GPU needs to access a heap or a resource, it can not rely on this page fault swap file mechanism. The developer has to manage paging memory in and out of VRAM or system ram :
- This applies for GPU VRAM and system RAM, where resources can both reside !
- GPU memory allocation is resident when it is in VRAM
- CPU/system memory allocation is resident when the RAM pages are pinned (marked as non swappable to disk)

Residency refers to the GPU having access to a heap, managing allocated memory's availablity to the GPU when it needs it, and evicting it back when unused.

As a developer we have to be careful not to overcommit memory : physical RAM is a scarce resource these days ! The amount of physical memory budget available (free) is know  as the budget :
- Use `IDXGIAdapter3::QueryVideoMemoryInfo` and `IDXGIAdapter3::RegisterVideoMemoryBudgetChangeNotificationEvent` to know the memory budget
- It can fluctuate during executing (because of other processes)

If we overlow the physical RAM budget, the Windows video memory manager (VidMM, part of DirectX graphics kernel) will not fail immediately :
- It tries its best to keep the program running
- It will use slower memory available (such as demoting heap from GPU VRAM to CPU ram, etc...) or even evict (swap) the pages to disk
- It an result in slower execution, which can be seen on low memory GPU systems
- This applies to programs, user-mode drivers (UMD) and kernel-mode drivers (KMD) using graphics memory resources

On a discrete GPU system, we can consider that the GPU has two banks/pools of memory available (`D3D12_MEMORY_POOL` / `DXGI_MEMORY_SEGMENT_GROUP`) :
- L0 (system/host memory) : system RAM (`D3D12_MEMORY_POOL_0` == `DXGI_MEMORY_SEGMENT_GROUP_LOCAL`)
- L1 (device memory) : GPU VRAM (`D3D12_MEMORY_POOL_1` == `DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL`)

On windows, VidMM allocates a certain amount of system RAM to be available for graphics (even with a discrete GPU) :

```c++
TotalSystemMemoryAvailableForGraphics = MIN((TotalSystemMemory * 80%), MAX((TotalSystemMemory - 16GB), (TotalSystemMemory * 50%))
```

This memory is only available at a single time for a driver : other drivers can evict their own pages while a new one uses it.

Newly created heaps and resources will be made resident by D3D12 (except if `D3D12_HEAP_FLAG_CREATE_NOT_RESIDENT` is used, forcing you to manually make it resident).
MakeResident, EnqueueMakeResident and Evict give the developer **manual** control over memory residency **at the heap (or committed resource which have an implicit heap) granularity**.
- MakeResident loads the swapped-out pages from disk, and re-allocates the physical memory (RAM or VRAM). It blocks the execution until it succeeds (or fails).
- EnqueueMakeResident (ID3D12Device3) makes heaps resident asynchronously (signaling a fence afterwards), with a flag allowing to overcommit memory or not
- Evict marks the heap for eviction. If VidMM needs memory, it will eventually swap the memory pages to disk, but avoids to
- Any request to make memory resident can fail, and this must be handled by the developer, even if there is enough physical memory available in total, if it is too fragmented
- You must call MakeResient (and the EnqueueMakeResident variant) the same number of times that Evict was called. There is a ref counting mechanism.

Every resource and heap referenced by an active command list must not be  evicted (but they might have been demoted to a slower memory region or swapped to disk by automatic VidMM eviction if running low on memory) !

Residency can not manually be controlled on some architectures without GPU virtual address space (test with ` D3D12_FEATURE_DATA_GPU_VIRTUAL_ADDRESS_SUPPORT`) :
- Legacy hardware and systems
- Even if supported, you need to be careful if `MaxGPUVirtualAddressBitsPerProcess` is nearly equal to available physical memory budget, Evict can become unreliable
- In that case, if your application supports it, destroying the heap (and its resource) is the only reliable way to free some memory

It is advised that programs specify their minimal supported amount of physical memory budget :
- `IDXGIAdapter3::SetVideoMemoryReservation`
- It should help the memory management system make better auto eviction choices
- Unreal Engine calls it in `FD3D12DynamicRHI::Init`, and sets it to `min(LocalMemoryInfo.AvailableForReservation, LocalMemoryInfo.Budget * 0.90f)`


On unified memory architectures (UMA) :
- Only one memory pool available (`D3D12_MEMORY_POOL_L0`)
TODO


Windows 10 version 1703 (Creators Update), `ID3D12Device1::SetResidencyPriority` has been added to manage automatic VidMM evictions :
- 5 priority buckets/levels are available, **but developers can add intermediate values**
- It allows to prioritize the automatic eviction of some heaps when running low on memory
- VidMM will try to physically evict the heaps that have a lower priority and that are still resident
- This gives slightly more control to the developer
- Doesn't affect already evicted heaps : they are either already swapped to disk or selected as piority candidates for getting physical memory back !
- If you don't specify a priority, the default algorithm will try to keep GPU-written heaps (RT, Depth/Stencil, UAVs) in physical RAM, differentiating them furthermore based on their size (the lowest 16 bits become a multiple of the heap size)

D3D12 provides the residency library for easy management of residency : https://learn.microsoft.com/en-us/samples/microsoft/directx-graphics-samples/d3d12-residency-starter-library-win32/.


Source (VidMM) : https://learn.microsoft.com/en-us/windows-hardware/drivers/display/video-memory-management-and-gpu-scheduling
Source : https://learn.microsoft.com/en-us/windows/win32/direct3d12/residency
Source : https://devblogs.microsoft.com/directx/coming-to-directx-12-more-control-over-memory-allocation/

# D3D12 resource heaps

DXGI_MEMORY_SEGMENT_GROUP_LOCAL = D3D12_MEMORY_POOL_L0
DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL = D3D12_MEMORY_POOL_L1 (not available if UMA)

To define the contraints when allocating a new heap, use `D3D12_HEAP_PROPERTIES` :
- Heap type (among predefined presets or CUSTOM)
- `CPUPageProperty` for custom CPU access and cache write policy (CPU no access, CPU write back, CPU write combine)
- `MemoryPoolPreference` for custom memory type choice (L1 = GPU VRAM, L0 = CPU system RAM)
- Adapter node masks



D3D12 provides 4 predefined `D3D12_HEAP_TYPE`.
When using one of these, you must not use `CPUPageProperty` or `MemoryPoolPreference` in `D3D12_HEAP_PROPERTIES`.

If you want to create your own custom heap type, set `D3D12_HEAP_PROPERTIES` :
- Use `D3D12_HEAP_TYPE_CUSTOM`
- Set a valid `CPUPageProperty`
- Set a valid `MemoryPoolPreference`

On non-UMA systems :

| Predefined heap type             | Used page property | Memory Type                                         | CPU Access ?  |
|----------------------------------|--------------------|-----------------------------------------------------|---------------|
| D3D12_HEAP_TYPE_UPLOAD           | WRITE_COMBINE      | L0 (System CPU RAM)                                 | Yes (CPU RAM) |
| D3D12_HEAP_TYPE_DEFAULT          | NOT_AVAILABLE      | L1 (GPU VRAM)                                       | No            |
| D3D12_HEAP_TYPE_READBACK         | WRITE_BACK         | L0 (System CPU RAM)                                 | Yes (CPU RAM) |
| D3D12_HEAP_TYPE_GPU_UPLOAD       | WRITE_COMBINE      | L1 (usually GPU VRAM through ReBAR, not guaranteed) | Yes           |

Here, we can see that these predefined `D3D12_HEAP_TYPE` just set the other two properiies automatically to common meaningful values.
`D3D12_HEAP_TYPE_DEFAULT` is the most commonly used.

Ex : D3D12_HEAP_TYPE_GPU_UPLOAD ⇔ WRITE_COMBINE + D3D12_MEMORY_POOL_L1

To create a heap, you need to fill the `D3D12_HEAP_DESC` struct :
- The heap memory alignment (use `ID3D12Device::GetResourceAllocationInfo` to query alignment for the resource type). 0 and `D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT` are 64KiB, `D3D12_DEFAULT_MSAA_RESOURCE_PLACEMENT_ALIGNMENT` is 4MiB ! Or specify your own based on what you've queried
- The size of the allocated heap (in bytes). Ideally, it should be a multiple of the alignment, otherwise memory would be wasted at the end
- `D3D12_HEAP_FLAGS` flag combination (allow/deny certain resource types, enable sharing for GPU only VRAM heaps)
- A `D3D12_HEAP_PROPERTIES` (see above)

This structure can be also obtained from an existing heap using `ID3D12Heap::GetDesc`.

Source : https://therealmjp.github.io/posts/gpu-memory-pool/
Source : https://asawicki.info/news_1755_untangling_direct3d_12_memory_heap_types_and_pools

# Heap and resource alignment

Each resource type has a required size and alignment (in bytes), both of which can be queried with `ID3D12Device::GetResourceAllocationInfo` :
- Input a list of `D3D12_RESOURCE_DESC` (which can correspond to not yet existing resources)
- Returns a **single** `D3D12_RESOURCE_ALLOCATION_INFO` with total size and alignment (in bytes) for **all the resources together** if they were to be allocated in the same heap. The order of the input matters, like in C++ with class member declarations on alignment/padding requirements.
- In case or error `D3D12_RESOURCE_ALLOCATION_INFO::SizeInBytes` is `UINT64_MAX`
- This is useless for buffers (without something called "tight alignment"), as they will all default to 64KiB alignment, which is probably too large for what you need
- `ID3D12Device4::GetResourceAllocationInfo1` is a nice improvement as it returns one `D3D12_RESOURCE_ALLOCATION_INFO1` per input resource desc, giving you exact size, alignment and offset within the heap
- Use these values for creating placed resources in an existing compatible heap
- It is important to note that these methods do not perform any kind of validation on the resource descs nor does it check if they can all be placed in the same heap (incompatible types based on supported resource heap tier)

As we saw earlier, when creating a heap, we must specify the alignment in `D3D12_HEAP_DESC::Alignment`. This alignement is used for the heap's base address and for each resource allocation placement.

Valid alignment values are :
- 0 (defaults to 64KiB)
- `D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT` 64KiB
- `D3D12_DEFAULT_MSAA_RESOURCE_PLACEMENT_ALIGNMENT` 4 MiB

64KiB is page table size in D3D12.

These basic alignment requirements may waste a lot of memory space when allocating resources within the heap :
- If you are allocating many small buffers as placed resources, they will all be allocated to increments of 64KiB, potentially wasting memory for padding
- In these specific cases, we can indeed consider that using a committed resource ensures a smaller memory heap...

To mitigate these issues, the D3D12 standard has evolved to support other alignements for resources :
- First, they defined a much lower bound on alignment values for specific placed resources ("small resources")
- Then in DirectX Agility SDK version 1.618, they introduced another feature known as "tight alignment" for both placed and committed resources

Heap creation and memory allocation hasn't changed in alignment requirements.

## Small resources placement
The default 64KiB (and 4 MiB for MSAA textures) alignment requirements were lifted for specific placement situations, called "small resources" :
- `D3D12_TEXTURE_LAYOUT_UNKNOWN` only !
- Not applicable to buffers, render targets or depth/stencil attachments
- The highest mip (mip 0) must have an estimated memory size strictly smaller than the default alignment (64KiB, 4MiB for MSAA)

In that case, you can use a lower alignment :
- 4KiB instead of 64KiB
- 64KiB instead of 4MiB for MSAA textures

This is a significant gain ! However, a huge downside is that buffers are not candidates for "small resource" alignment, they stay aligned at 64KiB increments.
**This only applies to placed resources, not committed resources (with an implicit heap).**

TODO : can ID3D12Device::GetResourceAllocationInfo test for small resource alignment

## Tight resource (placed and committed)

Under the hood, the *D*irectX *D*river *I*nfrastructure (DDI), has been supporting smaller resource placement alignments for a long time :
- Most IHV allow aligning buffers at 256 bytes boundaries (or even less) !

This new API updade adds the `D3D12_RESOURCE_FLAG_USE_TIGHT_ALIGNMENT` flag to `D3D12_RESOURCE_FLAGS`. Use it in `D3D12_RESOURCE_DESC` when querying memory allocation info in advance or when actually placing resources.
**Warning : when using this flag in `D3D12_RESOURCE_DESC` in conjunction with a non-zero `Alignment`, the user-provided alignment is NOT considered as a hard requirement. If it is too small, it gets clamped up to the required minimum tight alignment !**
- Some resource uses require a specific alignment, which you must specify using the `Alignment` field
- `ByteAddressBuffer` (Raw SRV) and `RWByteAddressBuffer` (Raw UAV) : 16B minimum
- RT AS build : 16B minimum
- `DispatchRays` shader binding table : 64B minimum
- RT CLAS / OMM : 128B
- CBV : 256B
- Most of these are available in C++ (`D3D12_RAW_UAV_SRV_BYTE_ALIGNMENT`...)

Here is the new valid ranges of supported alignments :

| Resource Type  | **Tight min requirement** | **Tight max requirement**   | _"Small" old requirement_    | _Default old requirement_ |
|----------------|---------------------------|-----------------------------|------------------------------|---------------------------|
| Buffer         | **8B**                    | **256B**                    | _64KiB (no "small" support)_ | _64KiB_                   |
| Texture        | **8B**                    | **64KiB / 4KiB if "small"** | _4KiB_                       | _64KiB_                   |
| Texture2D MSAA | **8B**                    | **4MiB / 64KiB if "small"** | _64KiB_                      | _4MiB_                    |

It can not go below 8 bytes (64 bits) because the GPU need to maintain support for 64 bits atomic operations, which have to be aligned to 8 bytes increments.
With this new version, we can see that the worst alignment required for a buffer is just 256 bytes, a huge improvement over the old 64KiB increments.
Textures still use the upper bound defined by "small" resources limits.

Access these constants in C++ :
- `D3D12_TIGHT_ALIGNMENT_MAX_PLACED_BUFFER_ALIGNMENT` : 256B
- `D3D12_TIGHT_ALIGNMENT_MIN_PLACED_RESOURCE_ALIGNMENT` : 8B

Committed resources also have their minimum alignment requirement lowered :

| Resource Type  | **Tight min requirement** | **Tight max requirement**   | _"Small" old requirement_    | _Default old requirement_ |
|----------------|---------------------------|-----------------------------|------------------------------|---------------------------|
| Buffer         | **4KiB**                  | **256B**                    | _64KiB (no "small" support)_ | _64KiB_                   |
| Texture        | **4KiB**                  | **64KiB / 4KiB if "small"** | _4KiB_                       | _64KiB_                   |
| Texture2D MSAA | **4Kib**                  | **4MiB / 64KiB if "small"** | _64KiB_                      | _4MiB_                    |

The minimum alignment for committed resources with "tight alignment" has to be 4KiB because VidMM allocates heaps at a 4KiB granularity : a committed resource and its implicit heap must be allocated at least following this 4KiB alignment requirement.

Access these constants in C++ :
- `D3D12_TIGHT_ALIGNMENT_MAX_COMMITTED_BUFFER_ALIGNMENT ` : 4KiB
- `D3D12_TIGHT_ALIGNMENT_MIN_COMMITTED_RESOURCE_ALIGNMENT` : 4KiB

Query the feature support with `D3D12_FEATURE_TIGHT_ALIGNMENT` or `CD3DX12FeatureSupport::TightAlignmentSupportTier()` for at least `D3D12_TIGHT_ALIGNMENT_TIER_1`.

## Does it affect heap creation and allocations ?
Resource heaps must still be allocated with 64KiB (or 4MiB if it will contain MSAA textures) alignment requirements.
These improvements only affect placed (and committed for "tight" alignment) resources.

TODO : resource tier

Source : https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ns-d3d12-d3d12_heap_desc
Source : https://microsoft.github.io/DirectX-Specs/d3d/D3D12TightPlacedResourceAlignment.html
Source : https://devblogs.microsoft.com/directx/agility-sdk-1-716-0-preview-tight-alignment/
Source : https://asawicki.info/news_1726_secrets_of_direct3d_12_resource_alignment

# Specific heap flags :
`D3D12_HEAP_FLAG_CREATE_NOT_RESIDENT` forces the heap to be made non resident, you then have to make it resident manually (MakeResident or EnqueueMakeResident).

`D3D12_HEAP_FLAG_CREATE_NOT_ZEROED` is an optimization that indicates the D3D12 runtime that it can avoid zero-initializing the memory, which can speed up the heap creation.
- This is just a hint, there is no guanrantee that it will have any effect
- This is only for **heap** creation. If you create a resource A in the heap, destroy it, create a resource B which happens to be mapped to a memory region over the old A, you might still be able to access traces of A's content !
- That's why some resources still need initialization (render targets, depth/stencil, resource after an aliasing barrier), use the appropriate command (Clear, DiscardResource, Copy)
- See : https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12device-createplacedresource#notes-on-the-required-resource-initialization


These new flags are available if :
- `ID3D12Device8` is available
- Or `D3D12_FEATURE_D3D12_OPTIONS7` can be queried
- They don't have a dedicated support flag

# D3D12 resource heap type D3D12_HEAP_TYPE_GPU_UPLOAD (ReBAR)


This new heap type is locaded in dedicated GPU VRAM (except when debugging with Pix where it gets placed in CPU RAM), and any resource created within it can be mapped from CPU. The memory can be used efficiently by GPU shaders for reading or UAV writes.

This memory region is uncached and write-combined (WC), just like a regular upload heap.

They can't be used with the following flags :
- D3D12_HEAP_FLAG_SHARED
- D3D12_HEAP_FLAG_SHARED_CROSS_ADAPTER
- D3D12_HEAP_FLAG_ALLOW_DISPLAY

 # D3D12 Resource creation

Use `D3D12_RESOURCE_DESC` or `CD3DX12_RESOURCE_DESC` with *d3dx12.h* with `ID3D12Device::CreateXXXResource`
Use `D3D12_RESOURCE_DESC1` or `CD3DX12_RESOURCE_DESC1` with *d3dx12.h* with `ID3D12Device8::CreateXXXResource1` (available since Windows 10 Build 20348).

`CD3DX12_RESOURCE_DESC` is very handy as it provides shortcut methods for declaring common resource types :
- `CD3DX12_RESOURCE_DESC::Buffer`
- `CD3DX12_RESOURCE_DESC::Tex1D`
- `CD3DX12_RESOURCE_DESC::Tex2D`
- `CD3DX12_RESOURCE_DESC::Tex3D`

Even though D3D12 treats buffer and textures of all dimensions (including cube textures) as generic resources (represented by `D3D12_RESOURCE_DESC` and `ID3D12Resource`), I chose to better differentiate them :
- Each texture dimension will have a separate type
- This allows to clearly define texture array and MSAA support in the type system directly


When a resource is created it is generally zero-initialized (either a comitted resource or a placed resource in a heap). The flag `D3D12_HEAP_FLAG_CREATE_NOT_ZEROED` hints the driver to skip this zero-initialization to avoid the overhead, but it doesn't guarantee anything.

Source : https://gpuopen.com/learn/using-d3d12-heap-type-gpu-upload/
Source : https://microsoft.github.io/DirectX-Specs/d3d/D3D12GPUUploadHeaps.html
Source : https://learn.microsoft.com/en-us/windows/win32/direct3d12/memory-management
Source : https://devblogs.microsoft.com/directx/coming-to-directx-12-more-control-over-memory-allocation/

# ID3D12Resource

ID3D12Resource, ID3D12Resource1, ID3D12Resource2

## ID3D12Resource

## ID3D12Resource1

Adds `ID3D12Resource1::GetProtectedResourceSession`

## ID3D12Resource2

Adds `ID3D12Resource2::GetDesc1` returning a `D3D12_RESOURCE_DESC1` which adds a field for sampler feedback region.

# D3D12 Texture layout

D3D12_TEXTURE_LAYOUT_UNKNOWN = device and implementation dependent, the usual one and the most performant
D3D12_TEXTURE_LAYOUT_ROW_MAJOR = usually for interchange with other processes, shading/streaming, serializing
Texels of the next row are stored contiguously in memory.
Textures : only supported for Texture2D, single mip level, single array slice, 64KiB alignment, no MSAA, no stencil, no YUV format.
This is used for buffers and for staging textures when uploading data from CPU.

TODO : others

# Texture arrays

Texture arrays store textures of the same size, format, MSAA settings and mip levels.

Texture array is only supported for Texture1D and Texture2D, the "DepthOrArraySize" field in `D3D12_RESOURCE_DESC` (and `D3D12_RESOURCE_DESC1`) serves as third dimension depth for 3D textures.

You can still make texture arrays by allocating contiguous textures and using descriptor indexing in shader (bindless).

In HLSL, there is a dedicated type for texture arrays SRV : `Texture1DArray` and `Texture2DArray`.

See : https://therealmjp.github.io/posts/gpu-memory-pool/

# Backbuffers

When manipulating `IDXGISwapChain`, you can get the associated backbuffers using `IDXGISwapChain::GetBuffer` which returns an `ID3D12Resource`.

You need to pass an index.

The backbuffers won't change during executing, until you call `IDXGISwapChain::ResizeBuffers` (to change format or resolution) :
- You can safely store your backbuffers in an array of `ComPtr<ID3D12Resource>` after initializing the 
- Before calling `ResizeBuffers`, all *outstanding* references to the backbuffers must be released
- Any reference (`ComPtr`) you made to the backbuffer is an *outstanding* reference, call `Reset` (or set to `nullptr`)
- When calling `ResizeBuffers`, there must be only 1 reference to each backbuffer : the swapchain itself

Provide a way to wrap all of current frame's resource with : https://github.com/microsoft/DirectX-Graphics-Samples/blob/master/Samples/Desktop/D3D12Multithreading/src/FrameResource.cpp