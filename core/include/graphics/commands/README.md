# Godot

Godot defines the enum `RecordedCommand::Type` which uniquely identifies command types :
- TYPE_BOTTOM_LEVEL_ACCELERATION_STRUCTURE_BUILD
- TYPE_BUFFER_CLEAR
- TYPE_BUFFER_COPY
- TYPE_BUFFER_UPDATE
- TYPE_DRAW_LIST
- TYPE_COMPUTE_LIST
- etc...

Note that only around 15 command types are provided.

Resource creation operations are not handled through this command system.

Inside the `RenderingDeviceGraph` class, equivalent methods expose command creation.

For instance `add_buffer_clear` inserts a `TYPE_BUFFER_CLEAR` command.

Each command type has its own packet/data struct, with a common field for the type. They all derive from `RecordedCommand` :
- Type (enum)
- adjacent_command_list_index ("pointer" to the next command in the memory buffer)
- Number of barriers


Here, the `RecordedBufferClearCommand` command type derives from `RecordedCommand` :
- It adds three fields for the buffer resource ID/handle, the offset and size

When recording this command :
- Memory is allocated using `_allocate_command(sizeof(RecordedBufferClearCommand), command_index)` which performs aligned alloc
- They don't seem to be using placement new, like Unreal Engine does, they just copy assign into the allocated memory with the base class constructor
- Then each field is manually initialized, starting with the type : `TYPE_BUFFER_CLEAR`

*I don't want to follow the same approach, having to manually set the type of command (enum) while the derived type of the class is already specified is error-prone and could lead to mismatches !*

Commands are 8 byte aligned, and stored in a `LocalVector<uint8_t>`.

The command is then registered using `_add_command_to_graph` which sets up resource tracking.

# Dawn

```c++
template <typename T>
DAWN_FORCE_INLINE T* AlignPtr(T* ptr, size_t alignment) {
    DAWN_RELEASE_ASSUME(IsPowerOfTwo(alignment));
    DAWN_RELEASE_ASSUME(alignment != 0);
    return reinterpret_cast<T*>((reinterpret_cast<size_t>(ptr) + (alignment - 1)) &
                                ~(alignment - 1));
}

template <typename T, partition_alloc::internal::RawPtrTraits Traits>
DAWN_FORCE_INLINE T* AlignPtr(raw_ptr<T, Traits> ptr, size_t alignment) {
    return AlignPtr(ptr.get(), alignment);
}
```

The [EncodingContext](https://github.com/google/dawn/src/dawn/native/EncodingContext.h) allocates and provides methods for iterating over registered commands.

Has a current state among :

```c++
enum class Status {
        Open,
        Finished,
        ErrorAtCreation,
        ErrorInRecording,
        Destroyed,
 };
```

Commands are stored in `CommandAllocator mPendingCommands;`.

The `CommandAllocator` is a NonCopyable class that efficiently stores the representation (small payload of each command).
```c++
CommandAllocator allocator;
DrawCommand* cmd = allocator.Allocate<DrawCommand>(CommandType::Draw);
// Initialize command payload
// Repeat allocation and filling commands

CommandIterator commands(allocator);
CommandType type;
while(commands.NextCommandId(&type)) {
    switch(type) {
    case CommandType::Draw:
        DrawCommand* draw = commands.NextCommand<DrawCommand>();
        // Do the draw
        break;
    }
}
```

The commands have to be consumed/extracted before destroying the command allocator.
Internally commands are linearly allocated in blocks, to amortize the cost of individual allocations :
```c++
using BlockDef = HeapArray<char>;
using CommandBlocks = std::vector<BlockDef>;
```

The `CommandAllocator` owns the `CommandBlock` where commands are allocated and recorded.

`CommandIterator` iterates over the commands:
- in a single `CommandAllocator` (constructor)
- or from a vector of `CommandAllocator` (`AcquireCommandBlocks` methods)
- The command blocks end up getting copied to a local member of `CommandIterator`, of type `CommandBlocks`

It provides several utility template methods :
```c++
template <typename E>
bool NextCommandId(E* commandId) {
    return NextCommandId(reinterpret_cast<uint32_t*>(commandId));
}
template <typename T>
T* NextCommand() {
    return static_cast<T*>(NextCommand(sizeof(T), alignof(T)));
}
template <typename T>
T* NextData(size_t count) {
    return static_cast<T*>(NextData(sizeof(T) * count, alignof(T)));
}
```

Under the hood it's just maths, pointer alignment and casts.

Command IDs are `uint32_t`. The command payload data is just after that.


# Unity (modern SRP architectures)

You can create your own derived class (script) based on `RenderPipeline` and override the following method :

```cs
protected override void Render(ScriptableRenderContext context, List<Camera> cameras)
```

You also have to create a derived class of `RenderPipelineAsset`, a scriptable object which holds configuration properties for your SRP and provides a `CreatePipeline` method constructing a new instance of your `RenderPipeline` class.

HDRP and URP are both derived classes of `RenderPipeline`.

See [this](https://docs.unity3d.com/Packages/com.unity.render-pipelines.core@17.6/manual/srp-custom.html) guide for creating your own SRP.

The `ScriptableRenderContext` is the main abstraction for execution commands :
- You can call commands directly on it (usually some high level commands like `DrawGizmos`)
- Or pass it a pre-recorded `CommandBuffer` (old API made compatible) with `ExecuteCommandBuffer`, adding the command buffer to the internal list of commands to execute
- After recording commands, just call `Submit`, and all commands will be translated and executed in that step, no matter which API you used to record them

*To execute a CommandBuffer immediately without deferring translation, use the old-style API : ` Graphics.ExecuteCommandBuffer`, `Camera.AddCommandBuffer` and `Light.AddCommandBuffer`.*

Source : https://docs.unity3d.com/Packages/com.unity.render-pipelines.core@17.6/manual/srp-using-scriptable-render-context.html
Source : https://docs.unity3d.com/6000.6/Documentation/ScriptReference/Rendering.ScriptableRenderContext.ExecuteCommandBuffer.html

# Dilligent Engine

The `DeviceContext` is the interfacce for implementstions that holds the main logic for recoding commands in a platform agnostic way.

It provides dozens of pure virtual methods for common operations :
- BuildTLAS
- SetShadingRate
- CopyTexture
- DispatchComputeIndirect

The arguments of these methods are unique structs payload :
- BuildTLASAttribs
- etc...

`DeviceContextBase` is the base implementation :
- It adds a few static functions for checking and validating some of these payload structs
- Some of the pure virtual methods are overridden for calling these validations functions on the payload parameter
- Ex : `DeviceContextBase<ImplementationTraits>::BuildBLAS` calls `VerifyBuildBLASAttribs`,
  Followed by `++m_Stats.CommandCounters.BuildBLAS;`
  It seems like these special commands that require special care have specific counters on top of `m_State.NumCommands`
- The rest stay pure virtual


Each graphics API backend has its own derived class, implementing each command's translation and execution :
- Performs direct command list recording, through ID3D12CommandList for example
- ++m_State.NumCommands;

The `DeviceContextStats` is owned by each `DeviceContext` :
- `m_Stats` in `DeviceContextBase`
- Counts the number of primitives (total, triangle, line and point)
- Stores a `DeviceContextCommandCounters` instance, which has many uint32 counters for total command cound and specific command numbers

A certain fixed number of deferred contexts can be created during initialization (they have their deferred flag set to true) :
- `IEngineFactoryD3D12::CreateDeviceAndContextsD3D12()`
- Number of contexts `EngineCI.NumImmediateContexts` and `EngineCI.NumDeferredContexts` read from a `EngineD3D12CreateInfo` struct passed in parameter, some kind of per-platform configuration struct
- An immediate context owns a command queue
- The [comments](https://github.com/DiligentGraphics/DiligentCore/blob/d4fe9c85a2011b4fd030a3cd107f5c46c94fbe8b/Graphics/GraphicsEngine/interface/GraphicsTypes.h#L3519) state that usually only 1 immediate context is present per type (copy, compute, graphics)
- If non zero number of deferred context, `CreateDeviceAndContextsD3D12` will create and return (through the pointer parameter) the requested number of deferred contexts
- For each immediate context, creates the appropriate queue automatically
- If `NumImmediateContexts` is 0, create the default immediate context and queue automatically
- When an immediate context is created, it is given a name, a supproted queue type enum (copy, compute, graphics), deferred is set to false, and it is given the queue inded (no queue reference)
- The creation of a deferred context is handled by the `RenderDevice` implementation, per graphics API backend, `CreateDeferredContext`, with queue type enum `COMMAND_QUEUE_TYPE_UNKNOWN`, deferred to true, and a base immediate context index, they are then added to and std::vector

Immediate contexts have access to a command queue while deferred contexts reference a base immediate context by index.

Each worker thread can then access its local deferred context in a thread safe manner if there is a 1-to-1 mapping between threads and deferred contexts. The creation of deferred contexts is protected by a mutex.

The deferred context associated with a thread can be queried using :
- `GetDeferredContext(thread_id)` on the render device


Call `FinishCommandList` on a deferred context (it is not allowed on immediate contexts) to get a command list (ex : `CommandListD3D12Impl`).
The deferred context is cleaned up and ready to be reused.
`ExecuteCommandLists` must then be called on an immediate context with that command list.


## D3D12

The D3D12 implementation adds its own layer, with `CommandContext`, which is just a wrapper over a ID3D12CommandList for convenience, with pooling.
This seems to be used by the Buffer and Texture implementations to execute creation commands directly, bypassing all device contexts and using a D3D12 command list directly, from a pool to avoid uneccessary memory allocation and creation overhead.

Regular device contexts in D3D12 also allocate the ID3D12CommandList using this method.

`CloseAndExecuteCommandContexts` does the final execution on the render device :
- Iterate over all contexts (immediate ?)
- Check that command list type matches the context's command list type
- Close the context, with an ID3D12CommandAllocator argument, which yields a ID3D12CommandList*, emplaced to a vector
- Free the command context : lock the pool's mutex, add the pointer back to the pool (`m_ContextPool`)
- You can then get a command context from the pool with `AllocateCommandContext`, requesting a queue enum type, which will be searched in the pool or newly allocated if not found

Source : https://github.com/DiligentGraphics/DiligentCore/blob/d4fe9c85a2011b4fd030a3cd107f5c46c94fbe8b/Graphics/GraphicsEngine/interface/DeviceContext.h#L1805

# BGFX

A `bgfx::Encoder` allows to record commands in a multithreaded architecture.

Obtain a new encoder for the current thread with `bgfx::begin(bool)`, optionally passing true if you want to get a new encoder from the pool even if called from the "API thread", which usually returns the same one.

After recording commands, call `bgfx::end(encoder)` on the previous encoder to submit the commands to be executed next frame.
The encoder is returned to the pool and must not be reused directly.

The encoder provides methods for the common operations :
- setScissor(uint16_t _x, uint16_t _y, uint16_t _width, uint16_t _height)
- setBuffer(uint8_t _stage, IndexBufferHandle _handle, Access::Enum _access)
- etc.

# Unreal Engine 5

FRHICommandList :
- "Deferred command list"
- Used by RDG and parallel rendering task on the render thread
- One per worker thread (TODO : how ? why ?)
- Doesn't execute anything, just records commands in memory blocks
- Call `FinishRecording` which sends an event
- `QueueAsyncCommandListSubmit` which does : GRHICommandList.Submit(BaseCmdLists, ERHISubmitFlags::None);
- `GRHICommandList` is the current `FRHICommandListExecutor`

FRHICommandListImmediate :
- The "real" command list
- One per frame (`FRHICommandListExecutor::GetImmediateCommandList()`)

The RHI Thread performs translation of recorded commands into the underlying graphics API's commands.
The RHI Thread is ignored if bypass is on.

RHI Submission Thread : 
- Created in `FD3D12DynamicRHI::InitializeSubmissionPipe()`
- Only enabled if :
    - `FPlatformProcess::SupportsMultithreading()`
    - `rhi.UseSubmissionThread` is either 1 (enabled but not if multi GPU) or 2 (always enabled)
    - If an `IRenderCaptureProvider` is available, check that `CanSupportSubmissionThread`
- Has highest priority (`TPri_Highest`) and name *RHISubmissionThread*
- When running, does an infinite loop and dequeus one `PendingPayloadsForSubmission` : `TArray<FD3D12Payload*>*`
- Each payload references a command queue, and it gets enqueued in this queue's `PendingSubmission`
- Then, for each queue, pop the `PendingSubmission`'s top
- Each payload contains a `CommandListsToExecute` array, and a bunch of barrier command lists


RHI Interrupt Thread :
- Created in `FD3D12DynamicRHI::InitializeSubmissionPipe()`
- Always created if `FPlatformProcess::SupportsMultithreading()`

https://www.youtube.com/watch?v=dKSHw_8vz3I

FRHIResource :
- Has a `std::atomic_uint` (32 bits) for the reference count and flags (first 30 bits : refcount, last 2 bits : IsMarkedForDelete, IsBeingDeleted)
- Has a `ERHIResourceType` enum for the resource type
- Has a `bCommitted` boolean
- `FRHIResource::GetResourceInfo(FRHIResourceInfo& OutResourceInfo) const` gives access to resource type, resource name, resource VRAM start and size, transient/valid/resident booleans
- `AddRef`/`Release`/`GetRefCount` access the refererence count and flags
- Derived classes : `FRHIView`, `FRHIBuffer`...

FRHITransientResource :
- Constructed from a `FRHIResource*`, a GPU virtual address (uint64), the hash and the size of the memory allocation
- `ERHITransientResourceType` : only Texture or Buffer
- Represents a short lived texture or buffer which can be reused between frames, to avoid creating and destroying resources every frame for intermediate computations
- This seems to be built mostly for the higher level RDG
- Passes are identified by an index and can call `Acquire` on this class
- This adds a small struct to a member array keeping track of which passes uses the resource. The first pass is found with `AcquirePasses.Min`
- The `DiscardPass` index is computed automatically using resource aliasing tracking (see `AddAliasingOverlap`)

Derived classes :
- `FRHITransientTexture`, provides a few casts and utility methods, such as creating SRV and UAV
- `FRHITransientBuffer`, provides the same

IRHITransientResourceAllocator :
- `FRHITransientResourceHeapAllocator` and `FRHITransientResourcePageAllocator` derived classes
- `virtual bool SupportsResourceType(ERHITransientResourceType Type) const = 0`
- Can create resources "inline" (directly) or asynchronously using the task system
- `CreateTexture`, `CreateBuffer` methods, which return a `FRHITransientTexture*` or `FRHITransientBuffer*` respectively
- `DeallocateMemory` method
- `Flush` to flush any pending allocation

FRenderResource :
- Owned by the Render thread

# Godot

`DriverResource` enum for resource types :
- DRIVER_RESOURCE_LOGICAL_DEVICE,
- DRIVER_RESOURCE_PHYSICAL_DEVICE
- DRIVER_RESOURCE_TOPMOST_OBJECT
- DRIVER_RESOURCE_COMMAND_QUEUE
- DRIVER_RESOURCE_QUEUE_FAMILY
- DRIVER_RESOURCE_TEXTURE
- DRIVER_RESOURCE_TEXTURE_VIEW
- DRIVER_RESOURCE_TEXTURE_DATA_FORMAT
- DRIVER_RESOURCE_SAMPLER
- DRIVER_RESOURCE_UNIFORM_SET
- DRIVER_RESOURCE_BUFFER
- DRIVER_RESOURCE_COMPUTE_PIPELINE
- DRIVER_RESOURCE_RENDER_PIPELINE

Resources identified by a 64 bits resource ID (`RID`) : https://github.com/godotengine/godot/blob/master/core/templates/rid.h#L38
- `std::uint_64_t` id available through `get_id` under the hood
- `RID_AllocBase` is the base class for generating new `RID`, without any kind of resource management

There is also a basic `ID` :
- `std::uint_64_t` id available through `get_id` under the hood
- Each resource type provides its own subtype (TextureID, BufferID...)
- Can be initialized from a `std::uint64_t` or a `void*`
- This is generally used to encode the graphics API specific pointer to a custom struct
- ```c++
  #define DEFINE_ID(m_name) \
	struct m_name##ID : public ID { \
		_ALWAYS_INLINE_ explicit operator bool() const { \
			return id != 0; \
		} \
		_ALWAYS_INLINE_ m_name##ID &operator=(m_name##ID p_other) { \
			id = p_other.id; \
			return *this; \
		} \
		_ALWAYS_INLINE_ bool operator<(const m_name##ID &p_other) const { \
			return id < p_other.id; \
		} \
		_ALWAYS_INLINE_ bool operator==(const m_name##ID &p_other) const { \
			return id == p_other.id; \
		} \
		_ALWAYS_INLINE_ bool operator!=(const m_name##ID &p_other) const { \
			return id != p_other.id; \
		} \
		_ALWAYS_INLINE_ m_name##ID(const m_name##ID &p_other) : ID(p_other.id) {} \
		_ALWAYS_INLINE_ explicit m_name##ID(uint64_t p_int) : ID(p_int) {} \
		_ALWAYS_INLINE_ explicit m_name##ID(void *p_ptr) : ID((uint64_t)p_ptr) {} \
		_ALWAYS_INLINE_ m_name##ID() = default; \
	};
  ```



`RID_AllocBase` stores the current `std::uint64_t` in a static atomic value (counter), increments and returns as a new `RID`.

`RID_Alloc` is a derived class that adds a way to allocate memory for resource (in chunks) and identifying them by `RID` :
- Templated (`<typename T, bool THREAD_SAFE = false>`) to allow a THREAD_SAFE bool variant, which is used in `if constexpr` blocks
- T is the type of the resource to allocate, so each RID_Alloc instance is for a specific resource type
- A Chunk contains a piece of data (in-place) T and a "validation" std::uint32_t
- Allocated but uninitialized chunks have a validation value of `0xFFFFFFFF`
- Chunks are stored in member `Chunk **chunks = nullptr` (continguous list of Chunk pointers, each scattered on the heap)
- A `uint32_t **free_list_chunks` member stores chunk indices which are free
- The constructor allows to choose the size of chunks (in bytes) and the maximum number of resources (elements T) allowed
  Default : 65536 bytes per Chunk, 262144 elements max
- Based on this, `elements_in_chunk` (number of T elements per chunk) is computed : `sizeof(T) > p_target_chunk_byte_size ? 1 : (p_target_chunk_byte_size / sizeof(T))`
- If THREAD_SAFE, chunk and free list memory is allocated in that constructor (`chunk_limit = (p_maximum_number_of_elements / elements_in_chunk) + 1`)
- The destructor checks if the current allocated resources count is > 0, in that case some memory wasn't freed. It loops over the chunks, checks if they are initialized (validation value MSB at 0) and calls the T destructor, then frees all chunk memory and free list memory
- `_allocate_rid` returns a new free RID, allocating new chunks if needed (especially in the non THREAD_SAFE case, where nothing is allocated in the constructor)
- The new RID is generated from then base `_gen_id`
- It is then taken, modulus with 0x7FFFFFFF, and truncated to 32 bits
- Like so :
  ```c++
  uint32_t validator = 1 + (uint32_t)(_gen_id() % 0x7FFFFFFF);
  uint64_t id = validator;
  id <<= 32;
  id |= free_index;
  ```
  It encodes the index of the element in the WHOLE list as the lowest 32 bits, and a generation index in the next 32 bits
- `get_or_null` returns a `T*` from a RID.
  ```c++
  uint64_t id = p_rid.get_id();
  uint32_t idx = uint32_t(id & 0xFFFFFFFF);
  ```
  If idx is higher than the max alloc, then it doesn't correspond to a valid resource (nullptr returned).
  Chunk is obtained like so :
  ```c++
  uint32_t idx_chunk = idx / elements_in_chunk;
  uint32_t idx_element = idx % elements_in_chunk;
  Chunk &c = chunks[idx_chunk][idx_element];
  ```

This class is never used directly, only through other utility classes :
- `RID_PtrOwner` uses composition and has a `RID_Alloc<T *, THREAD_SAFE> alloc` member : the resources aren't owned, just referenced
- `RID_Owner` the most common one, uses composition and has a `RID_Alloc<T, THREAD_SAFE> alloc;` member : resources are owned inline
- Used like : `RID_Owner<Buffer, true>` or `RID_Owner<VertexArray, true>`

The rendering device gives access to the resources through this method :
- `uint64_t get_driver_resource(DriverResource p_resource, RID p_rid = RID(), uint64_t p_index = 0)`
- https://github.com/godotengine/godot/blob/457470a8d0109b994bb8d6951b3abe5299fb6ee6/servers/rendering/rendering_device.cpp#L8713
- Giant switch statement that transforms the input RID into a "driver ID" (uint64)
- And pass it to `get_resource_native_handle`
- DRIVER_RESOURCE_COMMAND_QUEUE and DRIVER_RESOURCE_QUEUE_FAMILY use the member `main_queue.id` and `main_queue_family.id` and ignore the RID parameter
- DRIVER_RESOURCE_LOGICAL_DEVICE, DRIVER_RESOURCE_PHYSICAL_DEVICE and DRIVER_RESOURCE_TOPMOST_OBJECT are ignored
- For buffers, first search the RID in order in vertex, index, uniform, texture, storage buffers
- DRIVER_RESOURCE_SAMPLER

The logic is as follows :
- RID are used as indices in the RID_AllocBase registries, agnostic of the type
- Strongly typed IDs (TextureID, BufferID) offer type checking
- These strongly typed IDs are constructed from the TextureInfo or BufferInfo pointers (per graphics API)
- See `RenderingDeviceDriverD3D12::buffer_create`

```c++
struct Buffer {
		RDD::BufferID driver_id;
		uint32_t size = 0;
		BitField<RDD::BufferUsageBits> usage = {};
		RDG::ResourceTracker *draw_tracker = nullptr;
		int32_t transfer_worker_index = -1;
		uint64_t transfer_worker_operation = 0;
};
```

Stored in :
```c++
RID_Owner<Buffer, true> uniform_buffer_owner;
RID_Owner<Buffer, true> storage_buffer_owner;
RID_Owner<Buffer, true> texture_buffer_owner;
```

`get_resource_native_handle` is implemented per API backend (driver) :
- Takes as an imput a DriverResource (resource type enum) and a uint64 (resource driver ID)
- The ID is usually cast to a pointer type
- For textures (and buffers which also use the TextureInfo struct) :
  ```c++
  case DRIVER_RESOURCE_TEXTURE:
    const TextureInfo *tex_info = (const TextureInfo *)p_driver_id.id;
	if (tex_info->main_texture) {
	  tex_info = tex_info->main_texture;
	}
	return (uint64_t)tex_info->resource;
  ```
- TextureInfo is a D3D12 struct that contains : CD3DX12_RESOURCE_DESC, mip count, format, etc...
- Derives from ResourceInfo (D3D12 only), containing a ID3D12Resource pointer

Usage : `RDD::TextureID(RD::get_singleton()->get_driver_resource(RDC::DRIVER_RESOURCE_TEXTURE, p_src)`


# Wicked Engine

https://github.com/turanszkij/WickedEngine/blob/5f9f13c66080b25c4b897b95c5588037f63f8b55/WickedEngine/wiGraphicsDevice_DX12.cpp#L3212

Simple `Buffer` struct.
Containing a pointer to platform-specific data :
```c++
auto internal_state = wi::allocator::make_shared<Resource_DX12>();
internal_state->allocationhandler = allocationhandler;
buffer->internal_state = internal_state;
buffer->type = GPUResource::Type::BUFFER;
buffer->mapped_data = nullptr;
buffer->mapped_size = 0;
buffer->desc = *desc;
```

# D3D12

There are two tiers of resource heaps support :
- In TIER 1, heaps can only support resources of the same category. The categories are BUFFER, TEXTURES and RT (color, depth, stencil). In that case, when creating the heap, use one of the exclusive flags `D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS`, `D3D12_HEAP_FLAG_ALLOW_ONLY_NON_RT_DS_TEXTURES` and `D3D12_HEAP_FLAG_ALLOW_ONLY_RT_DS_TEXTURES`
- In TIER 2, resources of different categories can be present in the same heap. You can use the flag `D3D12_HEAP_FLAG_ALLOW_ALL_BUFFERS_AND_TEXTURES`
- Query using `D3D12_FEATURE_DATA_D3D12_OPTIONS::ResourceHeapTier` (`D3D12_RESOURCE_HEAP_TIER` enum) or `CD3DX12FeatureSupport::ResourceHeapTier` method

D3D12_RESOURCE_DIMENSION :
- UNKNOWN
- BUFFER
- TEXTURE (1D, 2D, 3D)

# Ideas

The command encoder provides method to start/stop recording and to emplace a new command.

Calling stop returns a CommandBuffer (containing the underlying graphics API command list).

Once a CommandBuffer has been created and has commands recorded, it can not be modified.

We must make sure that a command buffer is recorded within a single frame, so that it doesn't reference resources that may have been freed.

## Separation of APIs for resource creation and commands

All this deferred CommandBuffer handling is just for copy/compute/graphics commands.

Resource creation APIs should be much simpler and separate :
- Heaps
- Buffers
- Textures
- Descriptor tables
- PSO
- Root Signatures


Commands are stateful.

Must read : https://www.gijskaerts.com/wordpress/?p=112

See Qt QRhi resource : https://doc.qt.io/qt-6/qrhiresource.html

Resources in D3D12 with D3DX12 : https://stefanpijnacker.nl/article/directx12-resources-key-concepts/

D3D12 docs : https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ns-d3d12-d3d12_resource_desc
- They only consider Textures and Buffers as resources, not heaps, descriptor tables, views, PSO, root signatures, etc...

https://learn.microsoft.com/en-us/windows/win32/direct3d12/memory-management-strategies

Vulkan : https://www.asawicki.info/news_1682_human-friendly_classification_of_vulkan_resources

Vulkan objects : https://gpuopen.com/learn/understanding-vulkan-objects/#:~:text=Buffer%20and%20Image%20are%20two,graphics%20APIs%20as%20a%20texture.

Transient resource management in D3D12 : https://pavelsmejkal.net/Posts/TransientResourceManagement

https://interplayoflight.wordpress.com/2022/03/12/abstracting-the-api-for-a-toy-renderer/

https://www.kevin-gibson.com/blog/writing-a-bindless-gpu-abstraction-layer/

See : https://github.com/nuclex-shared/build-system/blob/b603ba603037d8156cab03a7b3202460abdf0680/cmake/cplusplus.cmake
See : https://developer.unigine.com/docs/latest/code/cpp/plugins/
See : https://github.com/n-c0d3r/NRE
See : https://harrylovescode.gitbooks.io/vulkan-api/content/chap04/chap04-windows.html (cool tutorial about creating windows in win32 and X server for Linux)
See : https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/tree/main
See : https://therealmjp.github.io/posts/ten-years-of-d3d12/
See : https://github.com/NVIDIA-RTX/NRI
See : https://www.intel.com/content/www/us/en/developer/articles/code-sample/sample-application-for-direct3d-12-flip-model-swap-chains.html
See : https://github.com/GameTechDev/DX12-Multi-Adapter/blob/master/DX12_MASample/Source/DXUtil.h
See : https://github.com/Agrael1/Wisdom/blob/master/src/include/wisdom/dx12/dx12_command_list.cpp
See : https://github.com/google/dawn/blob/main/src/dawn/native/ for wrapper API for graphics
See : https://github.com/HenriMichelon/vireo_rhi/blob/main/src/Vireo.ixx
See : https://github.com/GPUOpen-Drivers/pal/tree/dev/src/core
See : https://github.com/confettifx/the-forge
See : https://github.com/gopro/ngfx
See : https://media.contentapi.ea.com/content/dam/ea/seed/presentations/wihlidal-halcyonarchitecture-notes.pdf
^ EA SEED Halcyon architecture abstraction, must read
See : https://www.gijskaerts.com/wordpress/?p=112
See : https://gpuopen.com/learn/understanding-gpu-context-rolls/

See : https://zeux.io/2020/02/27/writing-an-efficient-vulkan-renderer/

See : https://dev.epicgames.com/community/learning/tutorials/DEwL/unreal-engine-a-frame-s-life

See : https://alextardif.com/RenderingAbstractionLayers.html

See : https://www.gijskaerts.com/wordpress/?p=112

TODO : Resizeable BAR memory
https://therealmjp.github.io/posts/gpu-memory-pool/
https://asawicki.info/news_1755_untangling_direct3d_12_memory_heap_types_and_pools
https://gpuopen.com/learn/get-the-most-out-of-smart-access-memory/

Integrate AMD AGS : https://gpuopen.com/amd-gpu-services-ags-library/
Integrate NVidia NVAPI : https://github.com/NVIDIA/nvapi/tree/main

Ideas for math library :
- Swizzle (with OpenGL style 0 swizzle)
- Builder pattern for transform matrices .translate(<...>).rotate(<...>)
- Literal operators for radians

GAL equivalent on Godot :
- 3.5 : [VisualServer](https://docs.godotengine.org/en/3.5/classes/class_visualserver.html)
- 4.0 : [RenderingServer](https://docs.godotengine.org/en/stable/classes/class_renderingserver.html)

See : https://github.com/FlaxEngine/FlaxEngine/blob/master/Source/Engine/GraphicsDevice/DirectX/DX12/GPUDeviceDX12.cpp

Integrate Khronos KTX texture format : https://github.com/KhronosGroup/KTX-Software

Shader compiler architecture :
- Each shader compiler is identified by a name, a platform support list, a graphics API, maybe a shader model
- They all register within a common service
- That service (broker) handles dispatching shader compilation requests to the appropriate shader compiler depending on the request's target platform, graphics API

See : https://github.com/FlaxEngine/FlaxEngine/blob/master/Source/Engine/ShadersCompilation/ShadersCompilation.cpp

---

# Plugins

## Windows

### D3D12 GAL (Graphics Abstraction Layer)
*Source code in plugins/Windows/D3D12GAL/*

The main plugin class is `D3D12GAL` (D3D12GAL.h and D3D12.cpp).
It is responsible for registering a new `IGraphicsService` implementation for D3D12, and correctly unloading it.


#### D3D12 Experimental Features

They are identified by a UUID and have to be individually enabled using `D3D12EnableExperimentalFeatures` from *d3d12.h*.

See : [https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-d3d12enableexperimentalfeatures](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-d3d12enableexperimentalfeatures)

This has to be called before ID3D12Device creation. Developer mode has to be enabled on the OS.

The list of D3D12 experimental features available is defined in *d3d12.h* :
- D3D12ExperimentalShaderModels
- D3D12TiledResourceTier4 (see : [https://microsoft.github.io/DirectX-Specs/d3d/D3D12TiledResourceTier4.html](https://microsoft.github.io/DirectX-Specs/d3d/D3D12TiledResourceTier4.html))
- D3D12MetaCommand (see : [https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nn-d3d12-id3d12metacommand](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nn-d3d12-id3d12metacommand))

See this list of NVidia D3D12 meta commands [https://gist.github.com/K0bin/09d02eaccc180296254621ecb7ab7db3](https://gist.github.com/K0bin/09d02eaccc180296254621ecb7ab7db3)
Use NVidia RTX MU library for raytracing acceleration structures memory management.

## Linux

### Vulkan GAL (Graphics Abstraction Layer)

Source : https://www.intel.cn/content/dam/develop/external/us/en/documents/api-without-secrets-introduction-to-vulkan-part-1-623619.pdf
https://www.intel.com/content/dam/develop/external/us/en/documents/api-without-secrets-introduction-to-vulkan-part-2-623623.pdf

# Enums

Usage like enum class ("scoped enum").

Compatible with switch statement (implicit conversion to integral type).

User readable string representation (at least conversion to straing, maybe parsing from string).

Easy conversion to underlying type.

Easy iteration over valid values (must work on non-sequential values and exclude special values like INVALID, MAX, NUM).
