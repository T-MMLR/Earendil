#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_LIST_H
#define EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_LIST_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Result.h> // EmptyResult
#include <graphics/commands/ICommand.h> // CommandPacket
#include <graphics/commands/CommandExecutionLane.h> // CommandExecutionLaneType


#include <vector> // std::vector
#include <cstdint> // std::byte
#include <cstddef> // std::size_t, std::ptrdiff_t
#include <memory> // std::align
#include <type_traits> // std::alignment_of
#include <utility> // std::forward
#include <string> // std::string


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
	 * D3D : ID3D12GraphicsCommandList7 Requires DirectX 12 Agilility SDK 1.7 or newer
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
	 * 
	 * 
	 */
	class ICommandList
	{
	private:
		/**
		 * @brief A CommandHeader is an internal structure used by the ICommandList to store information about each command packet :
		 * - Its type ID (unique type identifier)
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
			/**
			 * @brief Size of the CommandPacket in memory, without this header.
			 */
			std::size_t PacketSize;
		};

	public:
		EARENDIL_API explicit ICommandList(bool ImmediateExecution, CommandExecutionLaneType MaxCompatibility) noexcept;
		/**
		 * @brief Begin recordinhg commands. The command list must be in non-recording state.
		 * In this library, newly created command lists are expected to be in non-recording state, an initial call to Begin must always precede any command recording.
		 * @param BackingAllocator The encoder/allocator that will be used by the underlying graphics API to hold the commands. This could have been passed only in Close (when translating),
		 * but it needs to support immediate execution, hence the need to have it in Begin.
		 */
		EARENDIL_API void Begin(ICommandEncoder& BackingAllocator);
		EARENDIL_API void Close();

		/**
		 * @brief Overridden in IDirectCommandLista and IBundledCommandList.
		 * @return The command list type, either DIRECT or BUNDLE.
		 */
		virtual CommandListType GetCommandListType() const = 0;

		/**
		 * @brief Gets the current command encoder used by the grapgics API, when recording command.
		 * It is only valid to call when recording commands (see IsRecording) and should return the command encoded passed to the last call to Begin.
		 * @return The current command encoder or nullptr if not recording.
		 */
		virtual ICommandEncoder* GetCurrentCommandEncoder() = 0;
		

		template<CommandPacket T, typename... ArgsType>
		EmptyResult<std::string> EmplaceCommand(ArgsType&&... Args);

		template<CommandPacket T, typename... ArgsType>
		EmptyResult<std::string> EmplaceCommandWithDebugName(std::string DebugName, ArgsType&&... Args);

		template<CommandPacket T>
		[[nodiscard]] bool SupportsCommandType() const;

		template<typename Func>
		void ForEachCommand(Func&& Functor) const;

		EARENDIL_API bool IsImmediate() const;
		EARENDIL_API bool IsRecording() const;
		EARENDIL_API std::size_t GetCommandCount() const;
		EARENDIL_API std::size_t GetSizeInBytes() const;
		EARENDIL_API CommandExecutionLaneType GetCompatibleLane() const;

	protected:
		[[nodiscard]] virtual bool SupportsCommandType(const Earendil::Graphics::CommandID& ID) const = 0;
		/**
		 * @brief Performs actual execution/translation of the command packet.
		 * @param ID Command (opcode) ID.
		 * @param PacketData The packet (type matches concept CommandPacket).
		 */
		virtual void ExecuteCommandPacket(const Earendil::Graphics::CommandID& ID, const void *PacketData) = 0;
		/**
		 * @brief Called by Begin, allows each implementation to add its own checks and initialization
		 * @param BackingAllocator The new command encoder.
		 */
		virtual void OnBegin(ICommandEncoder& BackingAllocator) = 0;
		/**
		 * @brief Called by Close, allows each implementation to add its own checks and initialization
		 */
		virtual void OnClose() = 0;
	
	private:
		void TranslateDeferredCommands();

	private:
		CommandExecutionLaneType MaxCompatibleLane;
		/**
		 * @brief The backing memory for deferred commands. Should be empty when using immediate execution.
		 * Stored as : CommandHeader followed by the command packet (derived from CommandPacketBase)
		 */
		std::vector<std::byte> DeferredCommandBuffer;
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
		if (!IsRecording())
		{
			// We should be logging an error here
			return Error("Command list not opened for recording.");
		}

		// We are not using the parameterless version here as it checks for IsExecutionLaneTypeCompatible directly, and we want detailed error message
		// That's why the two checks are done separately
		if (!SupportsCommandType(T::TypeID))
		{
			return Error("Command type not supported.");
		}

		if (!IsExecutionLaneTypeCompatible(T::QueueCompatibility, GetCompatibleLane()))
		{
			// We should be logging an error here
			return Error("Command list lane not compatible with that command.");
		}


		if (IsImmediate())
		{
			// Construct
			T immediate_command(std::forward<ArgsType>(Args)...);
			// Execute command and don't store in buffer, don't increase DeferredCommandBufferSize
			ExecuteCommandPacket(T::TypeID, &immediate_command);
			++CommandCount;
			return {};
		}

		// They should both have the same alignment, so we can safely assume that no padding is needed
		const std::size_t bytes_needed{ sizeof(CommandHeader) + sizeof(T) };

		// If the required memory for storing the new command is above the capacity of the storage, resize
		if ((DeferredCommandBufferSize + bytes_needed) > DeferredCommandBuffer.capacity())
		{
			// Basic incremental grow, in the future, adopt a smarter strategy, such as growing the required number of bytes + a percentage of headroom
			// Since we are calling resize, which can result in a reallocation, we mustn't hold any pointer to the old memory
			// Can't use reserve, even though we are manually tracking actual size, because writing past size() is UB
			DeferredCommandBuffer.resize(DeferredCommandBufferSize + bytes_needed);
		}

		// Beware that after a reserve, the backing memory of the std::vector may have been reallocated, we need to query the end pointer afterwards

		std::byte *const ptr{ DeferredCommandBuffer.data() + DeferredCommandBufferSize };

		// Placement new the header and initialize
		CommandHeader *const header{ new (ptr) CommandHeader() };
		header->TypeID = T::TypeID;
		header->PacketSize = sizeof(T);

		constexpr std::size_t header_size{ sizeof(*header) };

		DeferredCommandBufferSize += bytes_needed;
		++CommandCount;
		ASSERT(DeferredCommandBufferSize <= DeferredCommandBuffer.capacity());

		// Placement new the packet and initialize
		std::ignore = new (ptr + header_size) T(std::forward<ArgsType>(Args)...);
		return {};
	}

	template<CommandPacket T, typename ...ArgsType>
	inline EmptyResult<std::string> ICommandList::EmplaceCommandWithDebugName([[maybe_unused]] std::string DebugName, ArgsType&& ...Args)
	{
		// In debug builds and in immediate execution mode, ignore DebugName
		// TODO : store the string in the command buffer
		return EmplaceCommand(std::forward(Args)...);
	}

	template<CommandPacket T>
	[[nodiscard]] inline bool ICommandList::SupportsCommandType() const
	{
		if (IsExecutionLaneTypeCompatible(T::QueueCompatibility, MaxCompatibleLane))
		{
			return false;
		}
		return SupportsCommandType(T::TypeID);
	}

	template<typename Func>
	inline void ICommandList::ForEachCommand(Func&& Functor) const
	{
		const std::byte *const start_ptr{ DeferredCommandBuffer.data() };
		const std::byte *const end_ptr{ start_ptr + DeferredCommandBufferSize };
		const std::byte *ptr{ start_ptr };

		std::size_t command_index{ 0 };

		// Avoids integer underflow :
		// - end_ptr is always >= ptr (no underflow during subtraction)
		while ((end_ptr - ptr) >= static_cast<std::ptrdiff_t>(sizeof(CommandHeader)))
		{
			ASSERT(command_index < CommandCount);
			const CommandHeader *const header{ reinterpret_cast<const CommandHeader*>(ptr) };

			// Full packet : header + data
			const std::size_t total_chunk_size{ sizeof(CommandHeader) + header->PacketSize };
			ASSERT(static_cast<std::size_t>(end_ptr - ptr) >= total_chunk_size);

			ptr += sizeof(CommandHeader);

			Functor(header->TypeID, header->PacketSize, ptr);

			ptr += header->PacketSize;
			++command_index;
		}
	}
}

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_LIST_H