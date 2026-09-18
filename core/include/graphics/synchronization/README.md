# D3D12

# Vulkan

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

## Intrapass barriers

Applied to ordering and memory synchronization of commands **within the same pass** (render or compute).

See : https://developer.apple.com/documentation/metal/synchronizing-stages-within-a-pass

## Fence

Applied to memory synchronization of commands across different passes (ex : render pass needs to wait for compute pass result) in the same queue.

## Intraqueue barrier

Synchronizes resources memory operations across differnt passes in the same queue, but coarser than a fence :
- Consumer queue barrier 
- Producer queue barrier

## Event

Synchronizes resources memory operations across all command queues.

## Shared Event

`MTLSharedEvent` :
- Synchronizes with CPU code
- Passes from other queues (and on any `MTLDevice`)

Usually, you should select the synchronization primitive with the smallest scope (ex : Intrapass barrier over Shared event).

Source : https://developer.apple.com/documentation/metal/resource-synchronization