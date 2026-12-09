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
#include <graphics/commands/CommandCommon.h> // ExecutionDomain
#include <graphics/synchronization/Fence.h> // SyncPoint
#include <graphics/synchronization/SynchronizationCommon.h> // Dependeny
#include <graphics/commands/private/CommandRecorder.h> // CommandRecorder

// Core commands
#include <graphics/commands/core/CommandProfilingEventMarker.h> // CommandProfilingEventMarker
#include <graphics/commands/core/CommandResourceDependency.h> // CommandResourceDependency


#include <vector> // std::vector
#include <cstdint> // std::byte, std::uint32_t
#include <cstddef> // std::size_t, std::ptrdiff_t
#include <memory> // std::align
#include <type_traits> // std::alignment_of, std::underlying_type_t, std::to_underlying
#include <utility> // std::forward
#include <string> // std::string
#include <string_view> // std::string_view
#include <span> // std::span, std::as_writable_bytes
#include <algorithm> // std::max, std::ranges::find
#include <array> // std::array


namespace Earendil::Graphics
{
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
	 * @brief List of core library command type IDs that need specific handling and shouldn't be exposed to implementations.
	 * 
	 * The array should not be modified by anyone other than core library developers.
	 * 
	 * The array variable is inline, meaning it will not be duplicated across multiple translation units.
	 */
	inline constexpr std::array CORE_COMMANDS_IDS{ Commands::Core::CommandProfilingEventMarker::TypeID, CommandID(Commands::Core::CommandResourceDependency::TypeID) };

	[[nodiscard]] constexpr bool IsCoreCommandID(CommandID TypeID) noexcept
	{
		return std::ranges::find(CORE_COMMANDS_IDS, TypeID) != CORE_COMMANDS_IDS.end();
	}

	// Use as much as possible, in compile time contexts
	template<typename T>
	concept CoreCommandPacket = CommandPacket<T> && IsCoreCommandID(T::TypeID);
	template<typename T>
	concept NonCoreCommandPacket = !CoreCommandPacket<T>;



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
	 * A command list can be reused (on the same queue) on D3D12 and Vulkan if reset ! It can not be submitted again if still executing (synchronize with fence).
	 * On Metal4, a command buffer is one shot. Since command list reuse is very specific and needs careful synchronization, we won't support it.
	 * 
	 * Unreal :
	 * - FRHICommandBase, has a pointer to the next command, and a pure abstract ExecuteAndDestruct(FRHICommandListBase& CmdList)
	 * - TRHILambdaCommand is a specialization, allowing to initialize with a lambda, executed in ExecuteAndDestruct
	 * - Some command list operations do a direct call to the underlying RHI (ex : GDynamicRHI->RHIEndUpdateTexture3D)
	 * - Some other record and enqueue a platform agnostic command  (ALLOC_COMMAND(FRHICommandSetStaticUniformBuffers)(UniformBuffers))
	 * - The reason why some command are recorded directly to the underlying RHI command list while others are recorded in a platform agnostic way is unclear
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
	 * NGFX : https://github.com/gopro/ngfx/blob/develop/src/ngfx/graphics/CommandBuffer.h
	 */
	class ICommandList : public DebugName
	{
	private:
		enum class CommandListState : std::uint8_t
		{
			/**
			 * Command list is created and ready to start recording commands by a call to Begin.
			 */
			CREATED,
			/**
			 * @brief Command list can record commands, synchronization dependencies and event markers. Begin has been called and Close hasn't yet been called.
			 * 
			 * You can use EmplaceCommand, EmplaceCommandWithDebugName, EmplaceResourceDependency and BeginSplitResourceDependency.
			 */
			RECORDING,
			/**
			 * @brief The command list has been closed after a call to Close, and can be submitted.
			 */
			CLOSED
		};
	public:
		/**
		 * @param ImmediateExecution Whether the command list executes all emplaced command graphics API calls immediately or stores them as an intermediate representation for later translation.
		 * @param AllowProfilingMarkers Specifies whether profiling markers can be added as commands, if false they won't even be recorded and just be no-op. This will cause the underlying deferred command buffer to be smaller if markers are disabled.
		 * @param DomainRestrictionMask A bitfield mask value of the execution domain that are accepted. Any command emplaced that doesn't match a set bit of this bitfield will be rejected (an error value will be returned). Profiling markers commands are always accepted if AllowProfilingMarkers is true. The default value is ExecutionDomain::ALL which disables any restriction.
		 */
		EARENDIL_API explicit ICommandList(bool ImmediateExecution, bool AllowProfilingMarkers, std::underlying_type_t<ExecutionDomain> DomainRestrictionMask = std::to_underlying(ExecutionDomain::ALL)) noexcept;
		virtual ~ICommandList() noexcept = default;
		
		/**
		 * @brief Begin recording commands. The command list must be in non-recording state (CommandListState::CREATED).
		 * In this library, newly created command lists are expected to be in non-recording state, an initial call to Begin must always precede any command recording.
		 * but it needs to support immediate execution, hence the need to have it in Begin.
		 */
		EARENDIL_API void Begin();
		EARENDIL_API void Close();

		/**
		 * @brief Overridden in IDirectCommandList and IBundledCommandList only.
		 * @return The command list type, either DIRECT or BUNDLE.
		 */
		virtual CommandListType GetCommandListType() const = 0;
		
		// Can't call this command with one of the core/internal specific commands. Checked at compile time and enforced by the type system !
		// For CommandProfilingEventMarker, please use one of the specialized functions
		template<NonCoreCommandPacket T, typename... ArgsType>
		EmptyResult<std::string> EmplaceCommand(ArgsType&&... Args);

		// Can't call this command with one of the core/internal specific commands. Checked at compile time and enforced by the type system !
		// For CommandProfilingEventMarker, please use one of the specialized functions
		// You can safely pass a temporary std::string, it will get copied in the called functions
		template<NonCoreCommandPacket T, typename... ArgsType>
		EmptyResult<std::string> EmplaceCommandWithDebugName(std::string_view DebugName, ArgsType&&... Args);

		// Will early return (with if constexpr) if CoreCommandPacket
		template<CommandPacket T>
		[[nodiscard]] bool SupportsCommandType() const;

		EARENDIL_API EmptyResult<std::string> EmplaceResourceDependency(const Dependency& ResourceDependency);
		EARENDIL_API Result<Dependency, std::string> BeginSplitResourceDependency(const Dependency& ResourceDependency);


		/**
		 * @brief Can not change during execution, set in constructor.
		 * @return Whether the command list executes the command on each emplace or stores them in a buffer before translating in the most optimized way in Close.
		 */
		EARENDIL_API bool IsImmediate() const;
		EARENDIL_API bool IsRecording() const;
		EARENDIL_API bool IsClosed() const;
		EARENDIL_API std::size_t GetCommandCount() const;
		/**
		 * @brief Gets the total size, in bytes, of the deferred command buffer.
		 * @return The size, in bytes, of the stored command buffer (before translation). 0 if immediate execution.
		 */
		EARENDIL_API std::size_t GetSizeInBytes() const;
		EARENDIL_API bool AllowsProfilingMarkers() const;
		EARENDIL_API bool HasExecutionDomainRestrictions() const;
		EARENDIL_API std::underlying_type_t<ExecutionDomain> GetAllowedExecutionDomains() const;
		EARENDIL_API std::underlying_type_t<ExecutionDomain> GetRecordedExecutionDomains() const;

		/**
 * @brief Called by IGraphicsLogicalDevice when submitting this command list, allows each implementation to add its own checks and optimization.
 */
		virtual void PreSubmitImpl() {};
		/**
		 * @brief Called by IGraphicsLogicalDevice after submitting this command list, allows each implementation to add its own checks and optimization.
		 */
		virtual void PostSubmitImpl() = 0;

	protected:
		[[nodiscard]] virtual bool SupportsCommandTypeImpl(Earendil::Graphics::CommandID ID) const = 0;

		/**
		 * @brief Performs actual execution/translation of the command packet.
		 * @param ID Command (opcode) ID.
		 * @param PacketData The packet (type matches concept CommandPacket), temporary data.
		 */
		virtual void ExecuteCommandPacketImpl(Earendil::Graphics::CommandID ID, std::span<const std::byte> PacketData) = 0;
		// Comes from the core command CommandResourceDependency which is not exposed to the implementations
		virtual void ExecuteResourceDependencyImpl(const Dependency& ResourceDependency) = 0;

		/**
		 * @brief Called by Begin, allows each implementation to add its own checks and initialization
		 */
		virtual void BeginImpl() = 0;
		/**
		 * @brief Called by Close, allows each implementation to add its own checks. Called right before command translation, the state of the command list if RECORDING.
		 */
		virtual void PreCloseImpl() {};
		/**
		 * @brief Called by Close, allows each implementation to add its own checks. Called after command translation, the state of the command list is CLOSED.
		 */
		virtual void PostCloseImpl() = 0;

	
	private:
		// Common method to emplace a command, used by the user-facing API methods EmplaceCommand, EmplaceCommandWithDebugName and EmplaceResourceDependency
		template<CommandPacket T, typename... ArgsType>
		EmptyResult<std::string> EmplaceCommandInternal(std::string_view OptionalDebugName, decltype(CommandHeader::PacketFlags) Flags, std::underlying_type_t<ExecutionDomain> Required, ArgsType&&... Args);

		// Core commands execution
		void ExecuteCoreCommandPacket(Earendil::Graphics::CommandID ID, std::span<const std::byte> PacketData);
		void ExecuteCommandProfilingEventMarker(const Commands::Core::CommandProfilingEventMarker& Command);

		/**
		 * @brief Performs actual execution/translation of the command packet (non-core commands). Core commands are executed through ExecuteCoreCommandPacket and not exposed to implementations.
		 * @param ID Command (opcode) ID.
		 * @param PacketData The packet (type matches concept NonCoreCommandPacket).
		 */
		void ExecuteCommandPacket(Earendil::Graphics::CommandID ID, std::span<const std::byte> PacketData);

		void TranslateDeferredCommands();

	public:
		static constexpr const char *const COMMAND_LIST_LOGGER{ "LogCommandList" };

	private:
		bool IsImmediateExecution{ false };
		/**
		 * Set in the constructor and doesn't change afterwards.
		 * A default value of ExecutionDomain::ALL means no restriction. ExecutionDomain::NONE disallows all commands.
		 * 
		 * HasExecutionDomainRestrictions queries whether this values has non ExecutionDomain::ALL restrictions.
		 */
		std::underlying_type_t<ExecutionDomain> ExecutionRestriction{ std::to_underlying(ExecutionDomain::NONE) };
		
		// Implied closure of the restriction, computed once in the constructor using ExecutionRestriction by enabling the implied flags
		std::underlying_type_t<ExecutionDomain> AllowedExecutionDomains{ std::to_underlying(ExecutionDomain::ALL) };
		// Initialized to NONE in Begin, union (with |=) of the domains required by the recorded commands
		std::underlying_type_t<ExecutionDomain> RequiredExecutionDomains{ std::to_underlying(ExecutionDomain::NONE) };

		CommandRecorder Recorder;

		/**
		 * @brief Number of executed commands (only if IsImmediateExecution). When not immediate execution, this is obtained from the CommandRecorder or TranslatedCommandsCount.
		 */
		std::size_t ImmediateCommandsCount{ 0 };
		/**
		 * @brief Number of executed commands (only if !IsImmediateExecution) after closing. When immediate execution, this is obtained from ImmediateCommandsCount.
		 */
		std::size_t TranslatedCommandsCount{ 0 };
		CommandListState CurrentState{ CommandListState::CREATED };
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

		// TODO : find a way to integrate this with the deferred command system, so that the command bundle gets executed or translated at the correct point
		virtual void ExecuteBundledCommandList(IBundledCommandList *TargetCommandList) = 0;
	};

	template<NonCoreCommandPacket T, typename ...ArgsType>
	inline EmptyResult<std::string> ICommandList::EmplaceCommand(ArgsType&& ...Args)
	{
		return EmplaceCommandInternal<T>({}, std::to_underlying(CommandPacketFlags::NONE), T::RequiredExecutionDomain, std::forward<ArgsType>(Args)...);
	}

	template<NonCoreCommandPacket T, typename ...ArgsType>
	inline EmptyResult<std::string> ICommandList::EmplaceCommandWithDebugName([[maybe_unused]] std::string_view DebugName, ArgsType&& ...Args)
	{
		// In non debug builds ignore DebugName
#if defined(EARENDIL_DEBUG)
		if (AllowsProfilingMarkers())
		{
			return EmplaceCommandInternal<T>(DebugName, std::to_underlying(CommandPacketFlags::HAS_DEBUG_NAME), std::forward<ArgsType>(Args)...);
		}
#endif
		return EmplaceCommandInternal<T>({}, std::to_underlying(CommandPacketFlags::NONE), T::RequiredExecutionDomain, std::forward<ArgsType>(Args)...);
	}

	template<CommandPacket T>
	[[nodiscard]] inline bool ICommandList::SupportsCommandType() const
	{
		if (HasExecutionDomainRestrictions() && (T::RequiredExecutionDomain & ~AllowedExecutionDomains))
		{
			return false;
			// Doesn't check agains EmplacedExecutionDomains, as this method could be called before its initialization in Begin
			/*if ((ExecutionRestriction & T::ExecutionCompatibility) == 0)
			{
				return false;
			}*/
		}

		// For CommandProfilingEventMarker and others
		if constexpr (CoreCommandPacket<T>)
		{
			return true;
		}

		return SupportsCommandTypeImpl(T::TypeID);
	}

	template<CommandPacket T, typename ...ArgsType>
	inline EmptyResult<std::string> ICommandList::EmplaceCommandInternal([[maybe_unused]] std::string_view OptionalDebugName, decltype(CommandHeader::PacketFlags) Flags, std::underlying_type_t<ExecutionDomain> Required, ArgsType&& ...Args)
	{
		using namespace std::string_literals;

		if (!IsRecording())
		{
			return Error("Command list not opened for recording. Please call Begin first (execute the command list beforehand if it was closed)."s);
		}

		// For non core commands, start by checking their compatibility. Core commands are always compatible.
		if constexpr (!CoreCommandPacket<T>)
		{
			// We are not using the parameterless version here as it also checks for HasExecutionDomainRestrictions/ExecutionRestriction directly, and we want detailed error message
			// That's why the two checks are done separately
			if (!SupportsCommandTypeImpl(T::TypeID))
			{
				return Error("Command type not supported."s);
			}
		}

		// Check if the new command's required domain intersects with the disallowed execution domains
		if ((Required & ~AllowedExecutionDomains) != 0)
		{
			return Error("Command list execution domain restrictions not compatible with that command."s);
		}

#if defined(EARENDIL_DEBUG)
		if (HasFlag(Flags, CommandPacketFlags::HAS_DEBUG_NAME))
		{
			ASSERT(AllowsProfilingMarkers());

			if (OptionalDebugName.empty())
			{
				return Earendil::Error("Command debug name must not be empty."s);
			}

			// Emplace a debug marker
			if (EmptyResult<std::string> res{ EmplaceCommandInternal<Commands::Core::CommandProfilingEventMarker>({}, std::to_underlying(CommandPacketFlags::NONE), Commands::Core::CommandProfilingEventMarker::RequiredExecutionDomain, std::string(OptionalDebugName), Commands::Core::ProfilingEventType::MARKER) }; res.IsError())
			{
				return res;
			}
		}
		// If HAS_DEBUG_NAME flag is disabled, check non empty debug name
		else if (!OptionalDebugName.empty())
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

		RequiredExecutionDomains |= Required;

		if (IsImmediate())
		{
			// Construct command argument
			T immediate_command(std::forward<ArgsType>(Args)...);
			// Execute command and don't store in buffer, don't increase DeferredCommandBufferSize, but increase CommandCount
			ExecuteCommandPacket(T::TypeID, std::as_writable_bytes(std::span<T, 1>{&immediate_command, 1}));
			++ImmediateCommandsCount;
			return {};
		}

		return Recorder.EmplaceCommand<T>(OptionalDebugName, Flags, std::forward<ArgsType>(Args)...);
	}
}

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_COMMAND_LIST_H