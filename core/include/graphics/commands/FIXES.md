# Alignment issues
Even though the CommandHeader class is alignas(COMMAND_ALIGNMENT), this is not enforced in EmplaceCommandInternal :
- The pointer is offset by sizeof(CommandHeader), which won't automatically align
- The packet data (T) is written immediately after, it should be aligned up

FIXED

# Debug name
Incorrect reading of debug name :
- ptr is already advanced past the end of the packet data, we just need to skip the padding (align up)

The assert `ASSERT(static_cast<std::size_t>(end_ptr - ptr) >= ...)` is wrong.

Maybe don't store the debug name length as a std::size_t (64 bits) but just as a std::uint16_t.

FIXED

# ForEachCommand
Maybe implement a more modern approach, through an interator ?

Gives access to non-const value in a const context, needs better const-ness !

# vector backing buffer

When calling vector.resize() (or reserve()), the bytes end up being copied but since the packets are not trivial :
- Lifetimes are not preserved
- Pointers may become invalid
- Old instances are not reliably moved and destroyed

Since we don't want to enforce trivially copyable types, use another allocation strategy.

FIXED

# Responsibilities

The command list shouldn't handle :
- Debug markers
- Explicit handling of the specific debug marker command
- Fence/Syncpoint synchronization (this is on the queue)

The encoder instance is called BackingEncoder, rename to avoir confusion.

# Multithreading

Implement

# Bugs

if (IsExecutionLaneTypeCompatible(T::QueueCompatibility, MaxCompatibleLane))
{
    return false;
}

Condition should be inverted

FIXED

if (HasFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME))
{
    ...
    AddEventMarker(OptionalDebugName);
}
else if (OptionalDebugName.empty())
{
    Flags = EnableFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME);
}

Second condition should be inverted

FIXED

CommandPacketFlags::PacketFlags should be of the enum underlying type

FIXED

ExecuteCommandProfilingEventMarker takes a command type, but always gets passed bytes through a span.

ForEachCommand should check when reading a new packet pointer that the required size is in the buffer

Redundant virtual inline in derived classes IBundledCommandList and IDirectCommandList