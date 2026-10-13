#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_LIST_H
#define EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_LIST_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/DebugName.h> // DebugName
#include <common/Bitflag.h> // ENUM_BITFLAG_OPERATORS
#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT_EQUAL, ASSERT
#include <common/Result.h> // EmptyResult
#include <graphics/commands/ICommand.h> // CommandPacket
#include <graphics/commands/CommandExecutionLane.h> // CommandExecutionLaneType
#include <graphics/commands/types/CommandProfilingEventMarker.h> // CommandProfilingEventMarker
#include <graphics/synchronization/Fence.h> // SyncPoint
#include <common/memory/ArenaAllocator.h> // ArenaAllocator


#include <vector> // std::vector
#include <cstdint> // std::byte, std::uint32_t
#include <cstddef> // std::size_t, std::ptrdiff_t
#include <memory> // std::align
#include <type_traits> // std::alignment_of, std::underlying_type_t
#include <utility> // std::forward
#include <string> // std::string
#include <string_view> // std::string_view
#include <span> // std::span, std::as_writable_bytes
#include <algorithm> // std::max


namespace Earendil::Graphics
{
	class ICommandEncoder;

	enum class CommandListType
	{
		/**
		 * @brief A primary command list that can be executed directly, containing all the required state and resources.
		 * It can be reused, if closed and reset properly, but it can't be executed from another command list.
		 *
		 * D3D12 : D3D12_COMMAND_LIST_TYPE_DIRECT or D3D12_COMMAND_LIST_TYPE_COMPUTE or D3D12_COMMAND_LIST_TYPE_COPY
		 * Vulkan : VK_COMMAND_BUFFER_LEVEL_PRIMARY
		 */
		DIRECT,
		/**
		 * @brief A bundle command list is a secondary type of command list that can be executed from a direct command list.
		 * Allows the graphics driver to preprocess and optimize the commands, and reuse them in multiple direct command lists, or multiple times in the same.
		 *
		 * D3D12 : D3D12_COMMAND_LIST_TYPE_BUNDLE
		 * Vulkan : VK_COMMAND_BUFFER_LEVEL_SECONDARY
		 */
		BUNDLE
	};

	// The bitflag support operators are defined below, in the global namespace
	enum class CommandPacketFlags : std::uint32_t
	{
		NONE = 0,
		// I am not a fan of stripping whole symbols, constants or functions with #if defined. This is defined in all build targets but shouldn't have any effect
		HAS_DEBUG_NAME = 1 << 0
	};
}

// Global namespace
ENUM_BITFLAG_OPERATORS(Earendil::Graphics::CommandPacketFlags)

static_assert(Earendil::BitFlag<Earendil::Graphics::CommandPacketFlags>);

namespace Earendil::Graphics
{

	/**
	 * Unreal Engine equivalent : FRHICommandListBase, FRHIComputeCommandList, FRHICommandList, FRHICommandListImmediate, FD3D12CommandList, FRHICommandBase
	 * D3D : ID3D12CommandList
	 * D3D : ID3D12GraphicsCommandList  pre Windows 1703 (requirement)
	 * D3D : ID3D12GraphicsCommandList1 pre Windows 1709 (requirement
	 * D3D : ID3D12GraphicsCommandList2 afterwards
	 * D3D : ID3D12GraphicsCommandList3
	 * D3D : ID3D12GraphicsCommandList4 (DXR, Render Passes)
	 * D3D : ID3D12GraphicsCommandList5 (VRS)
	 * D3D : ID3D12GraphicsCommandList6
	 * D3D : ID3D12GraphicsCommandList7 Requires DirectX 12 Agility SDK 1.7 or newer
	 * Vulkan : CommandBuffer
	 * NVidia NRI : https://github.com/NVIDIA-RTX/NRI/blob/main/Source/D3D12/CommandBufferD3D12.h
	 * 
	 * Vulkan Multithreading and safety : https://docs.vulkan.org/tutorial/latest/17_Multithreading.html
	 * D3D CPU efficiency : https://microsoft.github.io/DirectX-Specs/d3d/CPUEfficiency.html
	 * D3D12 command lists and bundles recording : https://learn.microsoft.com/en-us/windows/win32/direct3d12/recording-command-lists-and-bundles
	 * D3D12 abstraction, command "context" : https://alextardif.com/RenderingAbstractionLayers.html
	 * 
	 * Vulkan and D3D command recording is not thread safe. Each command list should be recorded on a single thread.
	 * 
	 * A naive implementation would provide a interface for a command list (also called command buffer) with virtual methods
	 * for each operation (draw, creating a buffer, etc...).
	 * 
	 * Each graphics API would have to provide their own derived implementation of the interface :
	 * - On D3D12, it would be a class that owns a ID3D12CommandList, implemented each call by calling the corresponding method on the D3D12 command list
	 * 
	 * This pattern is still not thread safe.
	 * 
	 * I favor a more flexible approach, the separation between platform agnostic commands, recorded in a command list (a mere storage memory area)
	 * and a command executor.
	 * 
	 * This is better as :
	 * - We have full control over how the commands are created and stored in memory, ideally allowing multithreaded recording
	 * - We defer the translation of the commands into graphics API-specific calls until the end
	 * - We can reorder, delete and optimize commands before executing them, as they are stored in a platform agnostic way, before getting actually recorded in the real underlying command list
	 * - We can build debug, replay and validation tools
	 * - We can easily serialize and deserialize commands for testing and deterministic replay
	 * - We can easily implement a render graph architecture, and correctly insert barriers
	 * 
	 * What we need :
	 * - A base interface for commands
	 * - A class for command list, that stores commands in recording order and allows multithreaded recording
	 * - Two threads can't record commands to the same command list or command lists that have the same command memory allocator
	 * - A base interface for command executor, which may support several phases (first analyze the command list, optimize, translate and execute each command)
	 * - The ability to execute all commands immediately, bypassing any platform agnostic command creation and translation, for easier debugging
	 * - Some command classes may be unsupported by some backends, we need to detect this and provide fallback
	 * 
	 * The context object handles the creation of command objects or their immediate execution if bypass is on.
	 * 
	 * Unreal :
	 * - FRHICommandBase, has a pointer to the next command, and a pure abstract ExecuteAndDestruct(FRHICommandListBase& CmdList)
	 * - TRHILambdaCommand is a specialization, allowing to initialize with a lambda, executed in ExecuteAndDestruct
	 * - Some command list operations do a direct call to the underlying RHI (ex : GDynamicRHI->RHIEndUpdateTexture3D)
	 * - Some other record and enqueue a platform agnostic command  (ALLOC_COMMAND(FRHICommandSetStaticUniformBuffers)(UniformBuffers))
	 * - The reason why some command are recorderd directly to the underlying RHI command list while others are recorded in a platform agnostic way is unclear
	 * - Command "wrapper" are recorded in FMemStackBase MemManager (in FRHICommandListBase)
	 * 
	 * FRHICommandListImmediate :
	 * - The command list abstraction
	 * - Usually one instance per frame, global GRHICommandList::GetImmediateCommandList()
	 * 
	 * 
	 * FRHICommandList :
	 * - Secondary command lists
	 * - Don't allow pipeline state change or resource creation, only draw and dispatch commands
	 * - Can be used for recording in other threads, in parallel
	 * - The render thread might start several tasks in parallel (using the task graph), each worker thread having its own FRHICommandList
	 * - The commands are merged back in the common FRHICommandListImmediate, which is then executed on the GPU
	 * 
	 * FRHICommandListExecutor :
	 * - One instance per frame, global GRHICommandList
	 * 
	 * r.RHICmdBypass 0/1 allows commands to be directly executed on the FRHICommandListImmediate, bypassing the platform agnostic command recording
	 * 
	 * Google Filament : https://github.com/google/filament/blob/764fe6cac9bdb4ba24d3d852344dfa04a5f70f75/filament/backend/include/private/backend/CommandStream.h#L196
	 * 
	 */
	class ICommandList : public DebugName
	{
	private:
		/**
		 * @brief A CommandHeader is an internal structure used by the ICommandList to store information about each command packet :
		 * - Its type ID (unique type identifier)
		 * - Flags (std::uint32_t)
		 * - Packet size
		 * 
		 * In the future, maybe a debug name could be added.
		 */
		struct alignas(COMMAND_ALIGNMENT) CommandHeader
		{
		public:
			/**
			 * @brief A short (4 bytes) unique command type identifier.
			 * Can be compared with ==.
			 */
			Earendil::Graphics::CommandID TypeID;
			std::underlying_type_t<CommandPacketFlags> PacketFlags;
			/**
			 * @brief Size of the CommandPacket in memory, without this header.
			 */
			std::size_t PacketSize;
		};
		// Type used to store the debug name length
		using DebugNameLengthType = std::size_t;

	public:
		/**
		 * @param ImmediateExecution 
		 * @param MaxCompatibility 
		 * @param AllowProfilingMarkers Disables profiling markers, which won't even be recorded and just be no-op.
		 */
		EARENDIL_API explicit ICommandList(bool ImmediateExecution, CommandExecutionLaneType MaxCompatibility, CommandListExecutionHint ExecutionHint, bool AllowProfilingMarkers) noexcept;
		/**
		 * @brief Begin recording commands. The command list must be in non-recording state.
		 * In this library, newly created command lists are expected to be in non-recording state, an initial call to Begin must always precede any command recording.
		 * @param BackingAllocator The encoder/allocator that will be used by the underlying graphics API to hold the commands. This could have been passed only in Close (when translating),
		 * but it needs to support immediate execution, hence the need to have it in Begin.
		 */
		EARENDIL_API void Begin(ICommandEncoder& BackingAllocator);
		EARENDIL_API void Close();

		/**
		 * @brief Overridden in IDirectCommandList and IBundledCommandList.
		 * @return The command list type, either DIRECT or BUNDLE.
		 */
		virtual CommandListType GetCommandListType() const = 0;

		/**
		 * @brief Gets the current command encoder used by the graphics API, when recording command.
		 * It is only valid to call when recording commands (see IsRecording) and should return the command encoded passed to the last call to Begin.
		 * @return The current command encoder or nullptr if not recording.
		 */
		virtual ICommandEncoder* GetCurrentCommandEncoder() = 0;
		

		template<CommandPacket T, typename... ArgsType>
		EmptyResult<std::string> EmplaceCommand(ArgsType&&... Args);

		// You can pass a temporary std::string, it will get copied in the called functions
		template<CommandPacket T, typename... ArgsType>
		EmptyResult<std::string> EmplaceCommandWithDebugName(std::string_view DebugName, ArgsType&&... Args);

		template<CommandPacket T>
		[[nodiscard]] bool SupportsCommandType() const;

		/**
		 * @brief 
		 * @tparam SelfT 
		 * @tparam Func A functor object. Parameters : CommandID command type ID, std::span<std::byte> raw packet data, std::string_view optional debug name, UserData void ptr
		 * @param Self Deducing this/explicit object parameter.
		 * @param Functor A functor object type. Parameters : CommandID command type ID, std::span<std::byte> raw packet data, std::string_view optional debug name, UserData void ptr
		 * @param UserData Arbitrary user data, usually the caller method's this pointer.
		 */
		template<typename SelfT, typename Func>
		void ForEachCommand(this SelfT&& Self, Func&& Functor, void *UserData);

		EARENDIL_API Result<Earendil::Graphics::SyncPoint, std::string> EmplaceNewGPUSyncPoint();
		EARENDIL_API EmptyResult<std::string> EmplaceGPUSyncPoint(SyncPoint Sync);
		EARENDIL_API EmptyResult<std::string> WaitGPUSyncPoint(SyncPoint Sync);

		EARENDIL_API EmptyResult<std::string> BeginGPUEvent(const std::string& EventName);
		EARENDIL_API EmptyResult<std::string> EndGPUEvent(const std::string& EventName);
		EARENDIL_API EmptyResult<std::string> AddEventMarker(const std::string& MarkerName);

		EARENDIL_API bool IsImmediate() const;
		EARENDIL_API bool IsRecording() const;
		EARENDIL_API std::size_t GetCommandCount() const;
		/**
		 * @brief Gets the total size, in bytes, of the deferred command buffer.
		 * @return The size, in bytes, of the stored command buffer (before translation). 0 if immediate execution.
		 */
		EARENDIL_API std::size_t GetSizeInBytes() const;
		EARENDIL_API CommandExecutionLaneType GetCompatibleLane() const;
		EARENDIL_API CommandListExecutionHint GetExecutionHint() const;
		EARENDIL_API bool AllowsProfilingMarkers() const;

	protected:
		[[nodiscard]] virtual bool SupportsCommandTypeImpl(const Earendil::Graphics::CommandID& ID) const = 0;

		/**
		 * @brief Performs actual execution/translation of the command packet.
		 * @param ID Command (opcode) ID.
		 * @param PacketData The packet (type matches concept CommandPacket).
		 */
		virtual void ExecuteCommandPacketImpl(const Earendil::Graphics::CommandID& ID, std::span<const std::byte> PacketData) = 0;
		/**
		 * @brief Called by Begin, allows each implementation to add its own checks and initialization
		 * @param BackingAllocator The new command encoder.
		 */
		virtual void OnBegin(ICommandEncoder& BackingAllocator) = 0;
		/**
		 * @brief Called by Close, allows each implementation to add its own checks and initialization
		 */
		virtual void OnClose() = 0;

		virtual Earendil::Graphics::SyncPoint GetNextGPUSyncPoint() = 0;
	
	private:
		template<CommandPacket T, typename... ArgsType>
		EmptyResult<std::string> EmplaceCommandInternal(std::string_view OptionalDebugName, decltype(CommandHeader::PacketFlags) Flags, ArgsType&&... Args);

		void ExecuteCommandProfilingEventMarker(const Commands::CommandProfilingEventMarker& Command);
		/**
		 * @brief Performs actual execution/translation of the command packet.
		 * @param ID Command (opcode) ID.
		 * @param PacketData The packet (type matches concept CommandPacket).
		 */
		void ExecuteCommandPacket(const Earendil::Graphics::CommandID& ID, std::span<const std::byte> PacketData);

		template<CommandPacket T>
		std::size_t GetCommandBlockSizeForSerialization(std::string_view OptionalDebugName, decltype(CommandHeader::PacketFlags) Flags);

		void HelperSerializeString(std::span<std::byte> RawBuffer, std::string_view String);
		void TranslateDeferredCommands();

	public:
		static constexpr const char *const COMMAND_LIST_LOGGER{ "LogCommandList" };
		/**
		 * @brief When an allocation happens, this will be the growth factor, based on the current DeferredCommandBuffer capacity.
		 */
		static constexpr float ALLOCATION_RESIZE_GROWTH_FACTOR{ 1.5f };

	private:
		CommandExecutionLaneType MaxCompatibleLane;
		CommandListExecutionHint Execution;
		/**
		 * @brief The backing memory for deferred commands. Should be empty when using immediate execution.
		 * Stored as : CommandHeader followed by the command packet (derived from CommandPacketBase)
		 */
		std::vector<std::byte> DeferredCommandBuffer;
		// ArenaAllocator DeferredCommandBuffer{ 64 * 1024 };
		/**
		 * @brief Size, in elements/bytes of DeferredCommandBuffer. Should be zero when using immediate execution.
		 */
		std::size_t DeferredCommandBufferSize{ 0 };
		/**
		 * @brief Number of commands registered. A command bundle is considered to be a single command.
		 * Even if immediate execution, it keeps track of the number of registered commands.
		 */
		std::size_t CommandCount{ 0 };
		bool IsImmediateExecution{ false };
		bool IsRecordingCommands{ false };
		bool ProfilingMarkers{ true };
	};

	class IBundledCommandList : public ICommandList
	{
	public:
		using ICommandList::ICommandList;
		EARENDIL_API virtual inline CommandListType GetCommandListType() const final override { return CommandListType::BUNDLE; }
	};

	class IDirectCommandList : public ICommandList
	{
	public:
		using ICommandList::ICommandList;
		EARENDIL_API virtual inline CommandListType GetCommandListType() const final override { return CommandListType::DIRECT; }

		virtual void ExecuteBundledCommandList(IBundledCommandList *TargetCommandList) = 0;
	};

	template<CommandPacket T, typename ...ArgsType>
	inline EmptyResult<std::string> ICommandList::EmplaceCommand(ArgsType&& ...Args)
	{
#if defined(EARENDIL_DEBUG)
		if (T::TypeID == Commands::CommandProfilingEventMarker::TypeID)
		{
			using namespace std::string_literals;
			return Error("For CommandProfilingEventMarker, please use one of the specialized functions."s);
		}
#endif
		return EmplaceCommandInternal<T>({}, std::to_underlying(CommandPacketFlags::NONE), std::forward<ArgsType>(Args)...);
	}

	template<CommandPacket T, typename ...ArgsType>
	inline EmptyResult<std::string> ICommandList::EmplaceCommandWithDebugName([[maybe_unused]] std::string_view DebugName, ArgsType&& ...Args)
	{
#if defined(EARENDIL_DEBUG)
		if (T::TypeID == Commands::CommandProfilingEventMarker::TypeID)
		{
			using namespace std::string_literals;
			return Error("For CommandProfilingEventMarker, please use one of the specialized functions."s);
		}
#endif
		// In non debug builds ignore DebugName
#if defined(EARENDIL_DEBUG)
		return EmplaceCommandInternal<T>(DebugName, std::to_underlying(CommandPacketFlags::HAS_DEBUG_NAME), std::forward<ArgsType>(Args)...);
#else
		return EmplaceCommandInternal<T>({}, std::to_underlying(CommandPacketFlags::NONE), std::forward<ArgsType>(Args)...);
		
#endif
	}

	template<CommandPacket T>
	[[nodiscard]] inline bool ICommandList::SupportsCommandType() const
	{
		if (IsExecutionLaneTypeCompatible(T::QueueCompatibility, MaxCompatibleLane))
		{
			return false;
		}
		if constexpr (T::TypeID == Earendil::Graphics::Commands::CommandProfilingEventMarker::TypeID)
		{
			return true;
		}
		return SupportsCommandTypeImpl(T::TypeID);
	}

	template<typename SelfT, typename Func>
	inline void ICommandList::ForEachCommand(this SelfT&& Self, Func&& Functor, void *UserData)
	{
		std::byte *const start_ptr{ Self.DeferredCommandBuffer.data() };
		std::byte *const end_ptr{ start_ptr + Self.DeferredCommandBufferSize };
		std::byte *ptr{ start_ptr };

		std::size_t command_index{ 0 };

		// Avoids integer underflow :
		// - end_ptr is always >= ptr (no underflow during subtraction)
		while ((end_ptr - ptr) >= static_cast<std::ptrdiff_t>(sizeof(CommandHeader)))
		{
			ASSERT(command_index < Self.CommandCount);
			CommandHeader *const header{ reinterpret_cast<CommandHeader*>(ptr) };
			ASSERT(header->PacketSize > 0);


			// Minimal block packet : header + packet data
			const std::size_t base_block_size{ sizeof(CommandHeader) + header->PacketSize };
			ASSERT(static_cast<std::size_t>(end_ptr - ptr) >= base_block_size);

			ptr += sizeof(CommandHeader);
			std::byte *packet_ptr{ ptr };

			const bool has_debug_name{ HasFlag(header->PacketFlags, CommandPacketFlags::HAS_DEBUG_NAME) };
			std::string_view debug_name{};
#if defined(EARENDIL_DEBUG)
			if (has_debug_name)
			{
				ASSERT(static_cast<std::size_t>(end_ptr - ptr) >= base_block_size + sizeof(DebugNameLengthType));
				DebugNameLengthType name_length{ *reinterpret_cast<DebugNameLengthType*>(packet_ptr + header->PacketSize) };
				ASSERT(static_cast<std::size_t>(end_ptr - ptr) >= base_block_size + sizeof(DebugNameLengthType) + name_length);
				ASSERT(name_length > 0);
				debug_name = std::string_view{ reinterpret_cast<char*>(packet_ptr + header->PacketSize + sizeof(DebugNameLengthType)), name_length };
			}
#else
			ASSERT_EQUAL(has_debug_name, false);
#endif

			Functor(header->TypeID, std::span<std::byte>(packet_ptr, header->PacketSize), debug_name, UserData);

			ptr += header->PacketSize;
			++command_index;
		}
	}

	template<CommandPacket T, typename ...ArgsType>
	inline EmptyResult<std::string> ICommandList::EmplaceCommandInternal([[maybe_unused]] std::string_view OptionalDebugName, decltype(CommandHeader::PacketFlags) Flags, ArgsType&& ...Args)
	{
		using namespace std::string_literals;

#if defined(EARENDIL_DEBUG)
		if (HasFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME))
		{
			if (OptionalDebugName.empty())
			{
				return Earendil::Error("Command debug name must not be empty."s);
			}

			// TODO : emplace a debug marker
			AddEventMarker(OptionalDebugName);
		}
		// If HAS_DEBUG_NAME flag is disabled, check non empty debug name
		else if (OptionalDebugName.empty())
		{
			// Add HAS_DEBUG_NAME
			Flags = EnableFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME);
		}
#else
		if (HasFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME))
		{
			// Maybe we could log a warning
			Flags = DisableFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME);
		}
#endif

		if (!IsRecording())
		{
			return Error("Command list not opened for recording. Please call Begin first (execute the command list beforehand if it was closed)."s);
		}

		// We are not using the parameterless version here as it also checks for IsExecutionLaneTypeCompatible directly, and we want detailed error message
		// That's why the two checks are done separately
		if (!SupportsCommandTypeImpl(T::TypeID))
		{
			return Error("Command type not supported."s);
		}

		if (!IsExecutionLaneTypeCompatible(T::QueueCompatibility, GetCompatibleLane()))
		{
			// We should be logging an error here
			return Error("Command list lane not compatible with that command."s);
		}

		if (IsImmediate())
		{
			// Construct command argument
			T immediate_command(std::forward<ArgsType>(Args)...);
			// Execute command and don't store in buffer, don't increase DeferredCommandBufferSize, but increase CommandCount
			ExecuteCommandPacket(T::TypeID, std::as_writable_bytes(std::span<T, 1>{&immediate_command, 1} /*std::span{&immediate_command, sizeof(T)}*/));
			++CommandCount;
			return {};
		}

		const std::size_t new_command_block_size_bytes{ GetCommandBlockSizeForSerialization<T>(OptionalDebugName, Flags) };
		const std::size_t needed_bytes{ DeferredCommandBufferSize + new_command_block_size_bytes };

		// If the required memory for storing the new command in the buffer is above the size of the storage, resize
		if (needed_bytes > DeferredCommandBuffer.size())
		{
			std::size_t new_capacity{
				std::max(static_cast<std::size_t>(DeferredCommandBuffer.capacity() * ALLOCATION_RESIZE_GROWTH_FACTOR),
					needed_bytes)
			};

			// Since we are calling resize, which can result in a reallocation, we mustn't hold any pointer to the old memory
			// Can't use reserve, even though we are manually tracking actual size, because writing past size() is UB
			// TODO : calling resize might cause a reallocation but destructors won't be called !!!
			DeferredCommandBuffer.resize(new_capacity);

			// Assert that new capacity can fit needed memory
			ASSERT(needed_bytes <= DeferredCommandBuffer.size());
		}

		// Beware that after a reserve, the backing memory of the std::vector may have been reallocated, we need to query the end pointer afterwards and not reuse the old pointers.

		std::byte *const ptr{ DeferredCommandBuffer.data() + DeferredCommandBufferSize };

		// Placement new the header and initialize
		CommandHeader *const header{ new (ptr) CommandHeader() };
		header->TypeID = T::TypeID;
		header->PacketFlags = std::to_underlying(CommandPacketFlags::NONE);
		header->PacketSize = sizeof(T);

		constexpr std::size_t header_size{ sizeof(*header) };

		DeferredCommandBufferSize += new_command_block_size_bytes;
		++CommandCount;
		ASSERT(DeferredCommandBufferSize <= DeferredCommandBuffer.capacity());

		// Placement new the packet and initialize
		std::ignore = new (ptr + header_size) T(std::forward<ArgsType>(Args)...);
#if defined(EARENDIL_DEBUG)
		if (HasFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME))
		{
			// Write debug name string
			HelperSerializeString(std::span<std::byte>{ptr + header_size + sizeof(T), new_command_block_size_bytes}, OptionalDebugName);
		}
#endif
		return {};
	}

	template<CommandPacket T>
	inline std::size_t ICommandList::GetCommandBlockSizeForSerialization(std::string_view OptionalDebugName, decltype(CommandHeader::PacketFlags) Flags)
	{
		// They should both have the same alignment, so we can safely assume that no padding is needed
		std::size_t block_size_bytes{ sizeof(CommandHeader) + sizeof(T) };
#if defined(EARENDIL_DEBUG)
		if (HasFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME))
		{
			// If a debug name is needed, add the size of the string length and the size of the string
			block_size_bytes += sizeof(DebugNameLengthType) + OptionalDebugName.size();
			// TODO : align to boundaries

			const std::size_t padding_bytes{ block_size_bytes % COMMAND_ALIGNMENT };
			block_size_bytes += padding_bytes;
		}
#endif
		return block_size_bytes;
	}
}

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_LIST_H