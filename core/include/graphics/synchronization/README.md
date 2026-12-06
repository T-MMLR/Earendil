# Types of issues that require synchronizations

## Execution point synchronization

## Memory visibility and cache flushes

Read about cache coherency protocols here : https://en.wikipedia.org/wiki/Cache_coherence#Coherency_protocol

## Textures layout transitions

Textures can be compressed on disk using any algorithm : it is your responsibility to decompress them on the CPU when before making them available for the GPU.

Some compression algorithms are supported on the GPU natively : the DXTn/BCn family, ETC or ASTC. They are a lossy family of compression formats, packing data in blocks. This is handled at the hardware level, in the texture mapping/processing units.
Compressed textures can sit in VRAM and be decompressed on the fly, by the TMU/TPU using fixed function decoders. Any data stored in a cache is therefore also compressed !
The sampled values in a shader (pixel, vertex or compute) is decompressed.

But even ignoring these particular compression scenario, texels aren't necessarily stored as-is, linearly, row by row (or column by column) in memory.
The texture layout refers to how the texture data is stored in memory, it is sometimes also called "swizzle".

D3D12 :
- `D3D12_TEXTURE_LAYOUT_UNKNOWN` : GPU hardware implementation dependent, the most likely to be the fastest
- `D3D12_TEXTURE_LAYOUT_ROW_MAJOR` : row major enforced (row by row, pitch linear). Usually for sharing (`D3D12_HEAP_FLAG_SHARED_CROSS_ADAPTER`) and upload/readback, 2D texture, single mip, no array, 64KB alignment, no MSAA.
- `D3D12_TEXTURE_LAYOUT_64KB_UNDEFINED_SWIZZLE` : arranged in 64KB tiles, in row major order. The layout within each tile is undefined and implementation dependent
- `D3D12_TEXTURE_LAYOUT_64KB_STANDARD_SWIZZLE` : the same 64KB tile arrangement, but the swizzle within each tile is defined.

See [this](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ne-d3d12-d3d12_texture_layout#remarks) for standard swizzle (Z-order curve) documentation.

Buffers in D3D12 are created in `D3D12_TEXTURE_LAYOUT_ROW_MAJOR`.


Source : https://themaister.net/blog/2020/08/12/compressed-gpu-texture-formats-a-review-and-compute-shader-decoders-part-1/
Source : https://alaingalvan.gitbook.io/a-trip-through-the-graphics-pipeline/chapter4-texture-samplers

# D3D12

In previous versions of the D3D API, the graphics driver did most of the heavy lifting and housekeeping when it came to resource states and synchronization.
This had a huge CPU overhead, and in D3D12 it is now the developer's responsibility to explicitly insert resource barriers.

The GPU is allowed to reorder commands and execute them concurrently if there is no synchronization.

## Resource Barrier (legacy API)

The type `D3D12_RESOURCE_BARRIER` represents all resource barriers/transitions types :
```c++
typedef struct D3D12_RESOURCE_BARRIER {
  D3D12_RESOURCE_BARRIER_TYPE  Type;
  D3D12_RESOURCE_BARRIER_FLAGS Flags;
  union {
    D3D12_RESOURCE_TRANSITION_BARRIER Transition;
    D3D12_RESOURCE_ALIASING_BARRIER   Aliasing;
    D3D12_RESOURCE_UAV_BARRIER        UAV;
  };
} D3D12_RESOURCE_BARRIER;
```

There is 3 types of resource barriers :
- TRANSITION (different usages, specify before and after states)
- ALIASING (different aliased resources, mapped to the same tile pool, only one can be "active" at a time)
- UAV (all UAV accesses before the barrier on that resource must complete before future accesses)

Flags :
- NONE
- BEGIN_ONLY (split barrier : start a resource transition, the resource is in no-access mode after that)
- END_ONLY (split barrier : ends a resource transition, the resource is available after that)

Using one of the union fields, you can fill your barrier parameters.

**[A]** `D3D12_RESOURCE_TRANSITION_BARRIER` :
- Transitions a resource (identified by a `ID3D12Resource*`) between two usages
- Subresource index (`UINT`), default `D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES` (`0xFFFFFFFF` = all subresources)
- State before : combination of flags (`D3D12_RESOURCE_STATES`)
- State after : combination of flags (`D3D12_RESOURCE_STATES`)
- This ensures that all operations related to the "before" state finish before the "after" state accesses, make previous writes available to future consumers according to the memory model. This may involve cache writeback, cache invalidation, metadata synchronization, decompression, or implementation-specific operations.
- Each device and implementation can interpret these as needed (some GPUs store data compressed but need to decompress it for read access)

**Resource "state" : encompasses both the layout of a subresource and the ways to access a subresource (UAV write, SRV read only, RenderTarget attachment...) in the same abstraction.**

The special `D3D12_RESOURCE_STATE_COMMON` is used for accessing a resource across different queues types (DIRECT / COMPUTE / COPY).
This is the state that a resource must be transitioned to when doing any work between DIRECT/COMPUTE and COPY queues.
**You don't need this state for accessing the resource between DIRECT and COMPUTE, just with COPY.**

When discarding (`ID3D12GraphicsCommandList::DiscardResource`) a render target or depth/stencil attachment, they must be in RENDER_TARGET and DEPTH_WRITE states respectively.
Textures that need CPU access/readback must be in COMMON state.
When presenting a backbuffer it needs to be in COMMON states (otherwise a debug layer warning is emitted).
Some states are read-only, read-write or write-only : only one write state bit can be set at a time. In that case, no read bit is allowed.

All operations on a COPY queue can support the resource being in COMMON state all the time (after the initial barrier), no need for further barriers : implicit state transitions can be used.

When doing a resource transition, all of the following can happen :
- GPU execution synchronization (any ongoing command/work accessing the subresource in the "before" state must be completed before any of the "after" state accesses)
- Resource layout change
- Memory cache flush (makes memory "visible"), decompression if needed

**[B]** `D3D12_RESOURCE_ALIASING_BARRIER` :
- Two resources aliasing transition
- `ID3D12Resource*` for before and after
- They are allowed to be `nullptr` at any time, **in which case `nullptr` means "any resource"**
- Even both of them can be `nullptr` at any time, telling the driver that **any placed or reserved/tiled resource** might be aliased (it makes no sense for committed resources)


**[C]** `D3D12_RESOURCE_UAV_BARRIER` :
- `ID3D12Resource*` for the resource, no other member !
- It is allowed to pass `nullptr`, to tell the driver about all UAV needing synchronization, although suboptimal
- All UAV accesses (read and writes) must be complete before any other UAV access on that same resource after the barrier
- Therefore, it prevents reordering and ensures memory visibility
- UAV barriers are often required when at least one side performs UAV writes


Insert any number of resource barriers using `ID3D12GraphicsCommandList::ResourceBarrier`. It is recommended to batch resource barriers insertion using this command by specifying an array of barriers instead of submitting them one at a time.


TODO : Implicit decay and promotion

To reduce unnecessary resource transition barriers, D3D12 does implicit transitions automatically :
- Decay (some states -> COMMON)
- Promotion (COMMON -> other state)
- But the rules are very specific, full of edge case, and complexify the understanding of barriers

See : [this](https://learn.microsoft.com/en-us/windows/win32/direct3d12/using-resource-barriers-to-synchronize-resource-states-in-direct3d-12#implicit-state-transitions) for more information on state promotion and decay.

Split barriers :
- Use flags BEGIN_ONLY and END_ONLY
- Allow transition overlap
- Hide decompression cost
- Increase scheduling flexibility to hide to cost of the barrier

Source : https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12graphicscommandlist-resourcebarrier
Source : https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ns-d3d12-d3d12_resource_barrier
Source : https://learn.microsoft.com/en-us/windows/win32/direct3d12/using-resource-barriers-to-synchronize-resource-states-in-direct3d-12

## Enhanced Barrier

Since Windows 11, version 22H2, the Enhanced Barrier API is available. The legacy API is complex, full of edge cases and unique implicit rules (such as stages promotions and decays). It also behaves differently between the COPY and other queues.
The GPU and graphics driver often have to make the worst-case assumptions, leading to unnecessary GPU work flushes (lower occupancy and performance).
Also, when several command lists batches are submitted (with `ID3D12CommandQueue::ExecuteCommandLists`), the driver may be too conservative and assume that all command lists are dependent on each other, and requires a full finish of the previous command list before starting the next one.
Barriers have a subresource mask : either all subresources (`D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES`) or a specific single subresource index. It is not possible to specify a subset of subresources.


Regular aliasing barriers are inefficient : they just provide the transition between two resources, without allowing to specify the state of the new resource, requiring the developer to also manually insert another barrier afterwards !
Regular aliasing barriers only allow to specify one *before* and one *after* resource, but what if your *after* resource overlaps several *before* resources ? You would have to use multiple aliasing barriers (asymmetric aliasing problem).

-> AMD Radeon RGP tool is excellent to visualize GPU work, pipeline stalls, GPU flushes and wasteful barrier usages

The Enhanced Barrier API aims at solving these shortcomings. It defines 3 types of barriers (also identified by the enum `D3D12_BARRIER_TYPE`) :
- Texture barriers `D3D12_TEXTURE_BARRIER` (cache flush/visibility, memory layout, execution dependency synchronization features). As the name implies, only for textures. Can be applied to all subresources or just a subset.
- Buffer barriers `D3D12_BUFFER_BARRIER` (cache flush/visibility, execution dependency synchronization features). Only for buffers. No notion of subresources for buffers !
- Global barriers `D3D12_GLOBAL_BARRIER` (cache flush/visibility, execution dependency synchronization features). For all resources. Can fullfill the role of legacy NULL UAV barriers or NULL/NULL transition barriers and do more ! Do not use on transitions that would require a texture layout change as it is unsupported.

It separates the abstract notion of "resource state" into execution synchronization, memory visibility synchronization and texture layout synchronization. 

The new enhanced barrier API is even more specific about which workload to synchronize, allowing to specify the exact stages and access types :
- `D3D12_BARRIER_SYNC` enum (ex : DRAW, VERTEX_SHADING, RAYTRACING...), which correspond to logical pipeline stages, not always to actual hardware stages
- Used in `SyncBefore` and `SyncAfter`
- Specific values encompass several stages : `D3D12_BARRIER_SYNC_DRAW` contains `D3D12_BARRIER_SYNC_INDEX_INPUT, D3D12_BARRIER_SYNC_VERTEX_SHADING, D3D12_BARRIER_SYNC_PIXEL_SHADING, D3D12_BARRIER_SYNC_DEPTH_STENCIL, and D3D12_BARRIER_SYNC_RENDER_TARGET`
- `D3D12_BARRIER_SYNC_ALL_SHADING` contains `D3D12_BARRIER_SYNC_VERTEX_SHADING`, `D3D12_BARRIER_SYNC_PIXEL_SHADING` and `D3D12_BARRIER_SYNC_COMPUTE_SHADING`
- `D3D12_BARRIER_SYNC_NON_PIXEL_SHADING` contains `D3D12_BARRIER_SYNC_VERTEX_SHADING` and `D3D12_BARRIER_SYNC_COMPUTE_SHADING`
- `D3D12_BARRIER_SYNC_ALL`
- `D3D12_BARRIER_ACCESS` enum (ex : VERTEX_BUFFER, RENDER_TARGET, DEPTH_STENCIL_READ, UNORDERED_ACCESS...)
- Used in `AccessBefore` and `AccessAfter`
- `D3D12_BARRIER_LAYOUT` enum for texture layouts only (ex : RENDER_TARGET, UNORDERED_ACCESS, SHADER_RESOURCE...)
- Used in `LayoutBefore` and `LayoutAfter

`D3D12_BARRIER_SYNC_NONE` specifies that no synchronization is needed (if used in `SyncBefore`, it means that the subresource wasn't accessed in the current `ExecuteCommandLists` scope, and the same for `SyncAfter`). Usually paired with `D3D12_BARRIER_ACCESS_NO_ACCESS` for `AccessBefore` and `AccessAfter`.
`D3D12_BARRIER_ACCESS_COMMON` a `AccessBefore` is discouraged because costly (it allows any access type with compatible layout). Use a more precise/granular access type.

Some texture layout contain the queue type name :
- `D3D12_BARRIER_LAYOUT_UNORDERED_ACCESS` VS `D3D12_BARRIER_LAYOUT_DIRECT_QUEUE_UNORDERED_ACCESS` VS `D3D12_BARRIER_LAYOUT_COMPUTE_QUEUE_UNORDERED_ACCESS`
- If you know that your resource accesses will only happen on a specific queue type, using these more specific layouts will allow to skip unnecessary decompression
- It is recommended to use the most specific layout possible, to avoid unnecessary GPU work
- Only a queue of a certain type can transition from/to a layout of that queue type (ex : a DIRECT queue can transition from/to `D3D12_BARRIER_LAYOUT_DIRECT_QUEUE_UNORDERED_ACCESS` but not `D3D12_BARRIER_LAYOUT_COMPUTE_QUEUE_UNORDERED_ACCESS`)
- See [this](https://microsoft.github.io/DirectX-Specs/d3d/D3D12EnhancedBarriers.html#command-queue-layout-compatibility) for the documentation on layout compatibilities with queue types
- See [this](https://microsoft.github.io/DirectX-Specs/d3d/D3D12EnhancedBarriers.html#command-queue-access-compatibility) for the documentation on access compatibilities with queue types

Specify the subresource(s) with `D3D12_BARRIER_SUBRESOURCE_RANGE` :
- Mip range (start index and count)
- Array slice range (start index and count)
- Plane slice range (start index and count)

For placed, aliased and tile mapping updated, textures, they needed to be initialized with a `Clear`, `Copy` or `Discard` operation before being used as a RenderTarget or Depth/Stencil attachment. It was necessary for the metadata to be valid.
Enhanced barrier API allows to specify a `D3D12_TEXTURE_BARRIER_FLAG_DISCARD` flag, which does a discard as part of the barrier.

When transitioning from `D3D12_BARRIER_LAYOUT_UNDEFINED` to any of the RenderTarget or Depth/Stencil layouts, the compression metadata must be initialized, using this flag is a good way !


All legacy API `ResourceBarrier` calls are internally converted and translated to enhanced barrier.

There is no equivalent of aliasing barriers :
- Wait for all accesses on the "before" resources to finish, flush writes if needed (perform all cache writeback and decompression)
- Transition to `D3D12_BARRIER_ACCESS_NO_ACCESS`
- Transition all "after" resources from `D3D12_BARRIER_LAYOUT_UNDEFINED` (to avoid memory flush) to the specified layout, and set `AccessBefore` to `D3D12_BARRIER_ACCESS_NO_ACCESS` and `AccessAfter` to your wanted state
- `D3D12_BARRIER_ACCESS_NO_ACCESS` is therefore the new access type for making the resource inaccessible/inactive
- Aliasing becomes an access transition problem

Split barriers :
- Use the specific `D3D12_BARRIER_SYNC_SPLIT` for `SyncAfter`
- And later for `SyncBefore` for the end of the split barrier
- But keep all other fields the same !
- Allowed within the same command list, across different command lists in the same `ExecuteCommandLists` batch, and across entirely different queues

Submit using `ID3D12GraphicsCommandList7::Barrier`.
`ID3D12Device10::CreateCommittedResource3`/`ID3D12Device10::CreatePlacedResource2`/`ID3D12Device10::CreateReservedResource2` allows to set the initial layout instead of initial state of the legacy API.

As always, use the D3DX12 helper types and functions : `CD3DX12_TEXTURE_BARRIER`, `CD3DX12_BUFFER_BARRIER`, `CD3DX12_TEXTURE_BARRIER`, `CD3DX12_BARRIER_SUBRESOURCE_RANGE`...

Test enhanced barrier support :

```c++
D3D12_FEATURE_DATA_D3D12_OPTIONS12 options12 = {};
bool EnhancedBarriersSupported = false;
if (SUCCEEDED(pDevice->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS12, &options12, sizeof(options12))))
{
    EnhancedBarriersSupported = options12.EnhancedBarriersSupported;
}
```
## Fences

Equivalent to Vulkan semaphores or Metal4 Events/Shared Events. CPU <-> GPU synchronization primitive.

Fences in D3D12 hold a 64 bit counter (the actual type is `UINT64`), which is incremented when the fence is signaled :
- `ID3D12Fence::Signal` to signal the fence from the CPU side
- `ID3D12CommandQueue::Signal` to signal the fence from the GPU side, after all submitted work has finished executing

The current value on the CPU can be accessed with `ID3D12Fence::GetCompletedValue`. When a D3D12 device is removed, all fences are signaled with value `UINT64_MAX`.
Creating a fence with a value of 0 and waiting for it to reach `UINT64_MAX` is therefore a clever way to detect if the D3D12 device is removed.

The counter is non monotonic, you can signal **any** value, but it is highly recommended to always increase the value.
This is a different behavior than Vulkan and Metal4, which require increasing values.

Use `ID3D12Fence::SetEventOnCompletion` to set up a win32 event to wait for the fence to reach a specific value.

The ID3D12Fence1 interface adds the `GetCreationFlags` method to query the fence creation flags.

Create a fence with `ID3D12Device::CreateFence` :
- Initial `UINT64` value (usually 0)
- A combination of `D3D12_FENCE_FLAGS`, usually `D3D12_FENCE_FLAG_NONE`
- `D3D12_FENCE_FLAG_SHARED` allows sharing the fence across different processes or ID3D12Device instances, **on the same GPU/adapter**
- `D3D12_FENCE_FLAG_SHARED_CROSS_ADAPTER` is needed for multi-GPU synchronization, usually requires resource heaps to be created with `D3D12_HEAP_FLAG_SHARED_CROSS_ADAPTER` (see : https://learn.microsoft.com/en-us/windows/win32/direct3d12/shared-heaps)
- `D3D12_FENCE_FLAG_NON_MONITORED` will disallow kernel-level tracking of the fence (and thus `SetEventOnCompletion`). Should only be used on outdated adapters that don't support monitored fences.


The enhanced barrier extension adds the following flags :
- `D3D12_FENCE_FLAG_ALLOW_COMMAND_LIST_BARRIERS` enabled the fence to be used for tracking command-list barriers, which is a new feature of this API
- `D3D12_FENCE_FLAG_ALLOW_QUEUE_AND_CPU_SYNC` specifies that the fence will be used for multi-queue and CPU synchronization, allowing specific optimizations and validation
- Both require `D3D12_FENCE_BARRIERS_TIER_1` and `D3D12_FEATURE_FENCE_BARRIERS`
- Fence barriers allow a fence to be signaled or waited for at a specific point in a command list while providing a regular barrier
- These have less overhead than split barriers
- Require `D3D12_FENCE_FLAG_ALLOW_COMMAND_LIST_BARRIERS`
- `D3D12EnableExperimentalFeatures(1, &D3D12FenceBarriersExperiment, nullptr, 0))`
- Use the interface `ID3D12CommandListFenceBarriers`
- This is still experimental (Agility SDK 1.719 preview)

Allows the GPU to signal/wait on a fence, within a command list, in-between commands.
Test for Fence Barriers (Tier 1) support (Agility SDK 1.719 preview).
For now, Tier 1 only allows WaitBarrier to wait for fences that have to be signal in the same command list execution context (SubmitCommandLists call).
In the future, Tier 2, should allow WaitBarrier to wait for any fence (signaled by CPU or other GPU queues or other GPU command lists).

In a complex application with multiple ID3D12Device instances :
- Create a fence on a ID3D12Device (the "creator" device), use a combination of `D3D12_FENCE_FLAG_SHARED` and `D3D12_FENCE_FLAG_SHARED_CROSS_ADAPTER` flags to allow sharing the fence across devices and adapters
- From the "creator" device, after creating the fence call `ID3D12Device::CreateSharedHandle`, passing that fence. You get a HANDLE to share with other devices. This method can also be used to share resources and heaps.
- On the "consumer" ID3D12Device, call `ID3D12Device::OpenSharedHandle` (or `OpenSharedHandleByName`) to get a pointer to the fence object 
- To create several actual independent ID3D12Device instances on an adapter, use AgilitySDK `ID3D12DeviceFactory` instead of the old `D3D12CreateDevice` which can return the same ID3D12Device instance/singleton for the same adapter

Source : https://learn.microsoft.com/en-us/windows/win32/direct3d12/fence-based-resource-management
Source : https://microsoft.github.io/DirectX-Specs/d3d/D3D12EnhancedBarriers.html

# Vulkan

## Fences

A `VkFence` has two states (signaled/unsignaled), it is essentially a binary semaphore. This is different from the D3D12 philosophy where a fence holds a monotonic counter.

`VkResetFences` allows to reset one or more fence objects : it sends an "unsignal" operation.

`vkQueueSubmit` and `vkQueueSubmit2` take an optional fence parameter which will be signaled once all command buffers have been executed.

During the main application loop, `vkAcquireNextImageKHR` can also signal a fence.

`vkGetFenceStatus` allows to query the current fence state :
- `VK_SUCCESS` : signaled
- `VK_NOT_READY` : unsignaled
- `VK_ERROR_DEVICE_LOST` : device lost error

`vkWaitForFences` allows to wait for one or more fences, optionally waiting for all or just the first one to be signaled, with a timeout. If the timeout is zero, it doesn't block and returns the state of the fence immediately (this is equivalent to a call to `vkGetFenceStatus`).


## Synchronization 2

This new API is part of the core since Vulkan 1.3

Many synchronization primitives of Vulkan 1.0 are now unified in a single `vk::DependencyInfo` structure (see : https://docs.vulkan.org/refpages/latest/refpages/source/VkDependencyInfo.html)

Synchronization 2 also introduces "Timeline Semaphores", which are similar to D3D12 Fences, with an increasing 64 bits counter, treating the CPU/GPU execution as a timeline.

Vulkan defines 3 memory properties (`VkMemoryPropertyFlagBits`) :
- Device Local ("fastest" memory segment/pool, like VRAM for a dGPU, shared RAM for UMA/iGPU)
- Host Visible (the memory can be accessed by the CPU, RAM accessible to the GPU through DMA or VRAM mapped through DMA or ReBAR)
- Host Coherent (same as "Host Visible" but guarantees that the caches are kept coherent and CPU/GPU see the same data without the need to flush caches)

Remember : "device" = the GPU, "host" = the system / CPU / main RAM
**Obviously the memory types have different performance impacts, generally "Device Local" is the fastest but requires careful memory synchronization while "Host Coherent" is simpler but can be less performant.**

The notion of memory dependency is not only useful for CPU <-> GPU communication.
A command "B" depending on the result of another one "A" :
- Needs execution synchronization and wait for "A" to finish executing
- Needs to access the resource produced by "A", and make sure it has been made "available" (= it isn't sitting in a cache, and has been written back to main memory pool)

Vulkan defines memory visibilities :
- "Availability" [producer] : an operation has flushed its caches and made the data written to a larger/more accessible area (ex : L1 -> L2 or L2 -> VRAM or L1 -> VRAM)
- "Visibility" [consumer] : also marks the local caches of the consumer as invalid, to force fetching up-to-date data from the accessible memory area
- When synchonizing memory, we need to do both so that availability and visibility operations "meet" on a common ground (usuallt L2 cache or VRAM)

Use `vk::PipelineStageFlagBits2` and `vk::AccessFlagBits2` to respectively describe execution (carry "happens-before" dependency) and memory synchronization.

In the initial Vulkan 1.0 synchronization API, the stages and access flags were common to all barriers submitted at the same time, forcing the developer to be too conservative, which created bottlenecks.

Now in Synchronization 2, each barrier has its own independent set of stage and access flags. Multiple barriers can be added to `vk::DependencyInfo`. We get more control and granularity and it avoids unnecessary synchronization which may create "pipeline bubbles" which were more common due to forcing the GPU to wait for all commands to finish executing at a certain point.

Now, with the correct combination of the stage and access flags, the GPU can correctly make the execution of commands synchronized and memory available and visible as needed.

The specific flag values "eNone" allows to disable the effect of the barrier on a stage or access explicitly.

Call `vkCmdPipelineBarrier2` on the command buffer to add the `vk::DependencyInfo` to the command buffer. Avoid calling too often, prefer batching several barriers in the same `vk::DependencyInfo`.

## Synchronization2 barrier types

There are 3 specific barrier types, that can be inserted in a `vk::DependencyInfo` :
- `vk::MemoryBarrier2` (coarser memory and execution barrier, affects **ALL** memory accesses of the specified type)
- `vk::BufferMemoryBarrier2` (more specific, allows to specify a memory subrange within that buffer)
- `vk::ImageMemoryBarrier2` (adds layout transitions, see `VkImageLayout`)

Image layout transitions are needed because each GPU may store images using specific schemes that are unknown in advance, and may not allow certain access types.

For example, an image attachment (render target) may be using DCC (Delta Color Compression) within tiles, which needs to be decompressed before accessing in a shader stage.
You can set the old (previous) layout member as "eUndefined", to indicate that the old data can be discarded, such as before a clear operation, allowing significant performance gains, by not decompressing the resource as it would have usually been the case.

Source : https://docs.vulkan.org/refpages/latest/refpages/source/VkPipelineStageFlagBits2.html
Source : https://docs.vulkan.org/refpages/latest/refpages/source/VkAccessFlagBits2.html

## Events commands (equivalent of D3D12 split barriers)

A barrier (even in Synchronization 2 API) can specify execution stages dependencies. Sometimes, these barriers perform heavy work (like texture layout transition involving decompression), which could add latency.
When submitting the barrier(s) with `vkCmdPipelineBarrier2` and `VkDependencyInfo` it will execute and make sure it is finished for the "dst" synchronization scope, while it might not always be needed. You may be tempted to defer the insertion of the barrier until the latest point possible, right before you will need the resource transition, but it doesn't change the fact that it requires the GPU to perform a potentially heavy work in-between stages "in the same pass" for instances.
With split barriers, you can indicate that the barrier starts, let the GPU and graphics driver make the best choices as to when to actually execute it, while providing when the barrier should have completed !

Uses a `VkEvent` : a synchronization primitives on the GPU for commands on the same queue.
`vkCmdSetEvent2` and `vkCmdWaitEvents2` on a `VkDependencyInfo`.

These add commands to the command buffers, that starts executing the dependencies barriers (setevent) and waits for it to finish (waitevents).

Any in-between work can be scheduled by the GPU to better run in parallel. Use this to hide performance intensive texture layout transition.
But just like D3D12 split barriers, the GPU driver is most likely able to detect the best way to overlap workloads by itself, so you can just use `vkCmdPipelineBarrier2`.

## Timeline semaphores

These supersede and replace `VkFence` (binary) and `VkSemaphore`.

A timeline semaphore performs CPU <-> GPU synchronization.

There are two types of timeline semaphores (`vk::SemaphoreType`) :
- Binary (only two states : signaled or unsignaled)
- Timeline (64 bits increasing counter, like `ID3D12Fence`)

`vk::SemaphoreWaitInfo` allows the **CPU** to wait for a specific semaphore value being reached/signaled by the **GPU** :
- You can actually specify several semaphores and their target values and wait for all of them in a single call
- Before, it required a fence (CPU <-> GPU sync)

`vk::SubmitInfo2` and `vk::SemaphoreSubmitInfo` allows the **GPU** to wait for a specific semaphore value being reached/signaled by the **GPU** :
- You can actually specify several semaphores and their target values and wait for all of them in a single call
- Before, it required a binary semaphore (GPU <-> GPU sync)
- Enqueue on the command buffer using `submit2`

The timeline semaphore now supersedes the fence and binary semaphore in many cases, providing a single, unified, execution synchronization primitive.

Which value to put in the semaphore ?
- It must increase !!
- Usually frame numer/index
- If you have several passes and want to provide granularity for waiting for them, use increments for each pass : `FrameIndex * FixedPassCount + PassIndex`
- You can query the value from the CPU using `VkDevice::getSemaphoreCounterValue`

When using multithreaded command submission :
- You can submit your command buffers independently, in any order you want
- If timeline semaphore dependencies are correctly inserted, the GPU will be able to execute the commands in order

Source : https://docs.vulkan.org/tutorial/latest/Synchronization/introduction.html

# Metal 4

Resource synchronization is the developer's responsibility when commands have an access conflict on the same resource.

These errors can result in :
- Non deterministic (and hard to reproduce) behavior
- Crashes

## Legacy

`MTL4Resource::hazardTrackingMode` :
- Legacy system, that enables resource hazard tracking which is an automatic memory dependency system
- It tries to delay (order later) write after reads have completed and forces subsequent operations (read/write) to wait for the write to finish
- Can be set to "default", "tracked" or "untracked"
- Only in "tracked" mode does the hazard tracking mechanism takes place
- Can also be set at a larger scope, on a `MTLHeap` instance
- Only works when commands are submitted to `MTLCommandQueue` (not `MTL4CommandQueue`)
- This is a legacy system that doesn't align with Metal 4 philosophy, and comes at a runtime overhead cost

## Newer synchronization mechanisms

For Metal 4 use explicit synchronization on the `MTL4CommandQueue`, as `hazardTrackingMode` is ignored on that type of command queue.

Insert synchronization primitives when read/writes commands need to be ordered on the same resource.

Render passes declare their attachment (`MTLRenderPassAttachmentDescriptor`) :
- = "RenderTarget"
- Specify load and store action
- "loadAction" is performed at the start of the pass
- "storeAction" and the end
- Needs synchronization with commands that access (read/write) these render target

For compute passes :
- May run concurrently on the GPU (in parallel of main graphics work)
- `MTLDispatchType.concurrent` (= async compute) VS `MTLDispatchType.serial`

Several memory operations have synchronization that the system guarantees :
- Atomic type access don't need synchronization (all passes access it serially)
- For render passes, each load/store operation of the attachments are run in draw call order and then in primitive order among the draw call
- Fragment shader load operation on ROP is guaranteed to be in primitive order
- Tile shader load/store operation are executed in the same order as tiles were dispatched

## Intrapass barriers (the most precise, within a single pass)

Applied to ordering and memory synchronization of commands **within the same pass** (render or compute). It shouldn't have any effect on other passes. It allows to resolve access conflicts between :
- Commands of the same pass
- Stages of the same pass

Stages in metal (`MTLStages`) :
- Each command is associated with a stage based on its type
- Vertex, Fragment, Tile, Object and Mesh stages are all handled by a MTL4RenderCommandEncoder
- Dispatch, Blit and AccelerationStructure stages are handled by a MTL4ComputeCommandEncoder
- MachineLearning stage is handled by MTL4MachineLearningCommandEncoder

Add an intrapass barrier with the method `barrier` (on any command encoder) :
```swift
func barrier(
    afterEncoderStages: MTLStages,
    beforeEncoderStages: MTLStages,
    visibilityOptions: MTL4VisibilityOptions = [ .device ]
)
```

Any command in this encoder corresponding to `beforeEncoderStages` doesn't begin after all `afterEncoderStages` have completed. It explicitly informs the GPU scheduler about the dependency.

The last parameter (`MTL4VisibilityOptions`) controls memory visibility (default = device GPU memory flush).

See : https://developer.apple.com/documentation/metal/synchronizing-stages-within-a-pass

## Fence (synchronize commands of different passes on the same queue, at precise points/commands)

A fence represents completion of prior GPU work, not a numeric timeline value like in D3D12.

Applied to memory synchronization of commands across different passes (ex : render pass needs to wait for compute pass result) in the same queue.
The commands can be from different command buffers (command lists), but must be on the same queue.

If you need to syncrhonize commands within the same pass, use an intrapass barrier.

*Note : on Metal3, a fence could be used across multiple queues on the same device. In Metal4, events and shared events are meant to be used instead.*

To synchronize specific passes with a fence :
- Create a fence with `makeFence` on the device
- Update (= signal in D3D12 terminology) a fence in the producer pass
- Wait for that fence in the consumer pass
- Fences don't store a numeric value like in D3D12 value

```swift
func updateFence(
    _ fence: any MTLFence,
    afterEncoderStages: MTLStages
)
```

```swift
func waitForFence(
    _ fence: any MTLFence,
    beforeEncoderStages: MTLStages
)
```

Note : the fence methods (update and wait) take effect at the point where they are recorded in the encoder (command list), allowing for fine-grained dependency synchronization.
The "after" and "before" stages parameters just allow to specify which stages to consider for synchronization.

Ex :
- [Pass 1] blit
- [Pass 1] updateFence(fence, afterEncoderStages: .blit)
- [Pass 2] dummy command
- [Pass 2] waitForFence(fence, beforeEncoderStages: .blit)
- [Pass 2] use resource

-> Waits for blit stage to finish executing before updating the fence, no matter if "dummy command" has finished executing

To reuse the fence, the first wait must be encoded before the new update.

## Intraqueue barrier (synchronizes passes on the same queue)

Synchronizes resources memory operations across different passes in the same queue, but coarser than a fence :
- Consumer queue barrier
- Producer queue barrier

The commands can be from different command buffers (command lists), but must be on the same queue.

They are coarser than fences :
- For a consumer queue barrier

### Consumer barriers

Usually needed when several passes modify a resource and it needs to be consumed afterwards by another pass.

You specify in the `beforeStages` the stages of the **current pass** (and future) to block until the barrier has finished.
In the `afterQueueStages` you set the stages of **earlier/previous passes** on the same queue that need to finish executing.

-> "Wait for all these earlier stages (`afterQueueStages`) to finish on all previous passes before executing these stages (`beforeStages`) of the current and upcoming pass".

So, the moment at which you insert the consumer barrier in the command buffer (command list) matters, as it will block all `beforeStages` stages of upcoming passes while the barrier is locked.

Consumer barriers are inserted in the command encoder by the consumer : it allows you to look backwards on already encoded commands, and specify a dependency on the commands you're about to encode.

## Producer barriers

The way to express the dependency is reversed : it is up to the producer to insert the barrier, not knowing which passes and commands will depend on it.
Synchronizes passes that modify a resource that need to be consumed afterwards by another pass.

**Instead of having each consumer encode its own consumer barrier, the producer can safely encode one producer barrier instead.**

You specify in `afterStages` the stages wait for execution to finish in the current pass and the previous ones. In `beforeQueueStages`, you
list the stages to block the execution of in the upcoming passes.


**Only available on Metal4 command encoders**

## Event

Synchronizes resources memory operations across all command queues. Unsigned 64 bits integer counter (starts at 0, can only increase).

Checks that the newly signaled numeric value is greater than the current one, which is not the case for D3D12 and Vulkan semaphores.

Used with `MTL4CommandQueue` :
- `waitForEvent(_:value:)`
- `signalEvent(_:value:)`

## Shared Event

`MTLSharedEvent` :
- Synchronizes with CPU code
- Passes from other queues (and on any `MTLDevice`)
- Across multiple devices : different CPUs, GPUs

Usually, you should select the synchronization primitive with the smallest scope (ex : Intrapass barrier over Shared event).

Source : https://developer.apple.com/documentation/metal/resource-synchronization


How to choose :
- Need to synchronize across queues or CPU/GPU : Events / Shared Events
- Need to synchronize on the same queue within the same pass (highest granularity) : intrapass barrier
- Need to synchronize on the same queue different passes : fence / consumer barrier / producer barrier


Producer / consumer barrier doesn't always imply write / read (respectively), just the order and the philosophy of synchronization.

The term "fence" in Metal4 context is a bit of a misnomer, because in D3D12 and Vulkan, fences refer to CPU/GPU synchronization primitives

# Feature set
- [A] Synchronization between workloads (indicate a dependency between commands or stages)
- [B] Memory access
- [C] Resource layout

[A] is needed to solve execution dependencies. Usually, the GPU guarantees the start of each command to be in the same order as the command list but doesn't enforce anything for the end of the executions.

[C] Can usually be inferred from [A] and [B]. Don't expose to the user.

Source : https://developer.nvidia.com/blog/advanced-api-performance-synchronization/
Source : https://devblogs.microsoft.com/directx/hardware-accelerated-gpu-scheduling/