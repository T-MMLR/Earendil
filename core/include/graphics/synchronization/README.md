# D3D12

In previous versions of the D3D API, the graphics driver did most of the heavy lifting and housekeeping when it came to resource states and syncrhonization.
This had a huge CPU overhead, and in D3D12 it is now the developer's responsibility to explicitely insert resource barriers.

## Resource Barrier (legacy API)

The type `D3D12_RESOURCE_BARRIER` represents all resource barriers/transitions :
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
- TRANSITION (different usages, specify before and after)
- ALIASING (different aliased resources, mapped to the same tile pool)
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
- This ensures that all operations related to the "before" state finish before the "after" state accesses, flushing cache to memory if necessary
- Each device and implementation can interpret these as needed (some GPUs store data compressed but need to decompress it for read access)

The special `D3D12_RESOURCE_STATE_COMMON` is used for accessing a resource across different queues types (DIRECT / COMPUTE / COPY).
This is the state that a resource must be transitioned to when doing any work between DIRECT/COMPUTE and COPY queues.
**You don't need this state for accessing the resource between DIRECT and COMPUTE, just with COPY.**

When discarding (`ID3D12GraphicsCommandList::DiscardResource`) a render target or depth/stencil attachment, they must be in RENDER_TARGET and DEPTH_WRITE states respectively.
Textures that need CPU access/readback must be in COMMON state.
When presenting a backbuffer it needs to be in COMMON states (otherwise a debug layer warning is emitted).
Some states are read-only, read-write or write-only : only one write state bit can be set at a time. In that case, no read bit is allowed.

All operations on a COPY queue can support the resource being in COMMON state all the time (after the initial barrier), no need for further barriers : implicit state transitions can be used.



**[B]** `D3D12_RESOURCE_ALIASING_BARRIER` :
- Two resources aliasing transition
- `ID3D12Resource*` for before and after
- They are allowed to be `nullptr` at any time, **in which case `nullptr` means "any resource"**
- Even both of them can be `nullptr` at any time, telling the driver that **any placed or reserved/tiled resource** might be aliased (it makes no sense for committed resources)


**[C]** `D3D12_RESOURCE_UAV_BARRIER` :
- `ID3D12Resource*` for the resource, no other member !
- It is allowed to pass `nullptr`, to tell the driver about all UAV needing synchronization, although suboptimal
- All UAV accesses (read and writes) must be complete before any other UAV access on that same resource after the barrier


Insert any number of resource barriers using `ID3D12GraphicsCommandList::ResourceBarrier`. It is recommended to batch resource barriers insertion using this command by specifying an array of barriers instead of submitting them one at a time.


Implicit decay and promotion

To reduce unnecessary resource transition barriers, D3D12 does implicit transitions automatically :
- Decay (some states -> COMMON)
- Promotion (COMMON -> other state)
- But the rules are very specific, full of edge case, and complexify the understanding of barriers

See : [this](https://learn.microsoft.com/en-us/windows/win32/direct3d12/using-resource-barriers-to-synchronize-resource-states-in-direct3d-12#implicit-state-transitions) for more information on state promotion and decay.

Split barriers

Source : https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12graphicscommandlist-resourcebarrier
Source : https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ns-d3d12-d3d12_resource_barrier
Source : https://learn.microsoft.com/en-us/windows/win32/direct3d12/using-resource-barriers-to-synchronize-resource-states-in-direct3d-12

## Enhanced Barrier

Since Windows 11, version 22H2, the Enhanced Barrier API is available.

## Fences

Equivalent to Vulkan semaphores or Metal4 Events/Shared Events.

# Vulkan

## Synchronization 2

This new API is part of the core since Vulkan 1.3

Many synchronization primitives of Vulkan 1.0 are now unified in `vk::DependencyInfo`.

It also introduces "Timeline Semaphores", which are similar to D3D12 Fences, with a counter, treating the CPU/GPU execution as a timeline.

Vulkan defines 3 memory types :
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
- "Availability" : an operation has flushed its caches and made the data written to a more accessible area (ex : L1 -> L2 or L2 -> VRAM or L1 -> VRAM)
- "Visibility" : also marks the local caches of the consumer as invalid, to force fetching up-to-date data from the accessible memory area

Use `vk::PipelineStageFlagBits2` and `vk::AccessFlagBits2` to respectively describe execution and memory synchronization.

In the initial Vulkan 1.0 synchronization API, the stages and access flags were common to all barriers submitted at the same time, forcing the developer to be too conservative, which created bottlenecks.

Now in Synchronization 2, each barrier has its own independent set of stage and access flags. Multiple barriers can be added to `vk::DependencyInfo`. We get more control and granularity and it avoids "pipeline bubbles" which were more common due to forcing the GPU to wait for all commands to finish executing at a certain point.

Now, with the correct combination of the stage and access flags, the GPU can correctly make the execution of commands synchronized and memory available and visible as needed.

The specific flag values "eNone" allows to disable the effect of the barrier on a stage or access explicitely.

Call `pipelineBarrier2` on the command buffer to add the `vk::DependencyInfo` to the command buffer. Avoid calling too often, prefer batching several barriers in the same `vk::DependencyInfo`.

## Synchronization2 barrier types

There are 3 specific barrier types, that can be inserted in a `vk::DependencyInfo` :
- `vk::MemoryBarrier2` (coarser memory and execution barrier, affects **ALL** memory accesses of the specified type)
- `vk::BufferMemoryBarrier2` (more specific, allows to specify a memory subrange within that buffer)
- `vk::ImageMemoryBarrier2` (adds layout transitions, see `VkImageLayout`)

Image layout transitions are needed because each GPU may store images using specific schemes that are unknown in advance, and may not allow certain access types.

For example, an image attachment (render target) may be using DCC (Delta Color Compression) within tiles, which needs to be decompressed before accessing in a shader stage.
You can set the old (previous) layout member as "eUndefined", to indicate that the old data can be discared, such as before a clear operation, allowing significant performance gains, by not decompressing the resource as it would have usually been the case.

## Timeline semaphores

There are two types of semaphores (`vk::SemaphoreType`) :
- Binary (only two states : signaled or unsignaled)
- Timeline (64 bits increasing counter, like `ID3D12Fence`)

`vk::SemaphoreWaitInfo` allows the **CPU** to wait for a specific semaphore value being reached/signaled by the **GPU** :
- You can actually specify several semaphores and their target values and wait for all of them in a single call
- Before, it required a fence (CPU <-> GPU sync)

`vk::SubmitInfo2` and `vk::SemaphoreSubmitInfo` allows the **GPU** to wait for a specific semaphore value being reached/signaled by the **GPU** :
- You can actually specify several semaphores and their target values and wait for all of them in a single call
- Before, it required a binary semaphore (GPU <-> GPU sync)
- Enqueue on the command buffer using `submit2`

The timeline semaphore now supersedes the fence and binry semaphore, providing a single, unified, execution synchronization primitive.

Which value to put in the semaphore ?
- It must increase !!
- Usually frame numer/index
- If you have several passes and want to provide granularity for waiting for them, use increments for each pass : `FrameIndex * FixedPassCount + PassIndex`
- You can query the value from the CPU using `VkDevice::getSemaphoreCounterValue`

When using multithreaded command submission :
- You can submit your command buffers independently, in any order you want
- If fences signal/wait are correctly inserted, the GPU will be able to execute the commands in order

Source : https://docs.vulkan.org/tutorial/latest/Synchronization/introduction.html

# Metal 4

Resource synchronization is the developer's responsibility when commands have an access conflict on the same resource.

These errors can result in :
- Non deterministic (and hard to reproduce) behavior
- Crashes


`MTL4Resource::hazardTrackingMode` :
- Legacy system, that enables resource hazard tracking which is an automatic memory dependency system
- It tries to delay (order later) write after reads have completed and forces subsequent operations (read/write) to wait for the write to finish
- Can be set to "default", "tracked" or "untracked"
- Only in "tracked" mode does the hazard tracking mechanism takes place
- Can also be set on `MTLHeap`
- Only works when commands are submitted to `MTLCommandQueue` (not `MTL4CommandQueue`)
- This is a legacy system that doesn't align with Metal 4 philosphy, and comes at a runtime overhead cost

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
- `MTLDispatchType.concurrent`

Several memory operations have synchronization that the system guarantees :
- Atomic type access don't need synchronization (all passes access it serially)
- For render passes, each load/store operation of the attachments are run in draw call order and then in primitive order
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

Any command in this encoder corresponding to `beforeEncoderStages` doesn't begin after all `afterEncoderStages` have completed. It explicitely informs the GPU scheduler about the dependency.

The last parameter (`MTL4VisibilityOptions`) controls cache flush (default = GPU memory flush).

See : https://developer.apple.com/documentation/metal/synchronizing-stages-within-a-pass

## Fence (synchronize commands of different passes on the same queue, at precise points/commands)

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

Consumer barriers are inserted in the commmand encoder by the consumer : it allows you to look backwards on already encoded commands, and specify a dependency on the commands you're about to encode.

## Producer barriers

The way to express the dependency is reversed : it is up to the producer to insert the barrier, not knowing which passes and commands will depend on it.
Synchronizes passes that modify a resource that need to be consumed afterwards by another pass.

**Instead of having each consumer encode its own consumer barrier, the producer can safely encode one producer barrier instead.**

You specify in `afterStages` the stages wait for execution to finish in the current pass and the previous ones. In `beforeQueueStages`, you
list the stages to block the execution of in the upcoming passes.


**Only available on Metal4 command encoders**

## Event

Synchronizes resources memory operations across all command queues.

Checks that the newly signaled numeric value is greater than the current one, which is not the case for D3D12 and Vulkan.

## Shared Event

`MTLSharedEvent` :
- Synchronizes with CPU code
- Passes from other queues (and on any `MTLDevice`)

Usually, you should select the synchronization primitive with the smallest scope (ex : Intrapass barrier over Shared event).

Source : https://developer.apple.com/documentation/metal/resource-synchronization


How to chose :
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

Source : https://developer.nvidia.com/blog/advanced-api-performance-synchronization/
Source : https://devblogs.microsoft.com/directx/hardware-accelerated-gpu-scheduling/