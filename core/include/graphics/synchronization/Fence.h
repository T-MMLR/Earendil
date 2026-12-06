#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_SYNCHRONIZATION_FENCE_H
#define EARENDIL_CORE_GRAPHICS_SYNCHRONIZATION_FENCE_H

#include <common/Result.h> // Result, EmptyResult
#include <common/event/Event.h> // Event
#include <common/DebugName.h> // DebugName

#include <string> // std::string
#include <cstddef> // std::size_t
#include <memory> // std::weak_ptr
#include <span> // std::span
#include <chrono> // std::chrono::milliseconds

namespace Earendil::Graphics
{
	enum class FenceStatus
	{
		NOT_REACHED,
		SIGNALED_REACHED,
		TIMEOUT
	};
	
	// TODO : provide async methods using coroutines or std::execution

	class ICountingFence : public Earendil::DebugName
	{
	public:
		virtual ~ICountingFence() = default;

		// Blocking call
		virtual Earendil::Result<FenceStatus, std::string> WaitForeverUntilDeviceRemoved() = 0;
		// Blocking call
		virtual Earendil::Result<FenceStatus, std::string> WaitValueReached(std::size_t Value) = 0;
		// Blocking call with timeout
		virtual Earendil::Result<FenceStatus, std::string> WaitValueReached(std::size_t Value, std::chrono::milliseconds TimeoutMilliseconds) = 0;
		virtual Earendil::Event<ICountingFence&, std::size_t> GetOnValueReachedEvent() = 0;

		virtual Earendil::EmptyResult<std::string> SignalFromCPU(std::size_t Value) = 0;
		virtual Earendil::Result<std::size_t, std::string> GetCurrentReachedCounter() = 0;
	};

	/**
	 * @brief A specific progress/milestone/step in the GPU pipeline, identified by an integer value associated with a counting fence.
	 */
	class SyncPoint
	{
	public:
		std::weak_ptr<ICountingFence> Fence;
		std::size_t Value;

	public:
		// Add utility methods : IsCurrentlyReached, SignalFromCPU, WaitCPU
	};

	/**
	 * @brief List of synchronization operations between the CPU and the GPU : signal or wait on fence around a unit of work.
	 */
	class CommandSubmissionSync
	{
	public:
		// Non-owning view of sync points to WAIT for before doing some work. Beware of the lifetime of those SyncPoints !
		std::span<SyncPoint> WaitBeforeExecuteSyncs;
		// Non-owning view of sync points to SIGNAL after doing some work. Beware of the lifetime of those SyncPoints !
		std::span<SyncPoint> SignalAfterExecuteSyncs;
	};

	/**
	 * @brief Can be implemented the same way as an ICountingFence under the hood.
	 */
	class IBinaryFence : public Earendil::DebugName
	{
	public:
		virtual ~IBinaryFence() = default;

		virtual Earendil::Result<FenceStatus, std::string> WaitForeverUntilDeviceRemoved() = 0;
		virtual Earendil::Result<FenceStatus, std::string> WaitValueReached() = 0;
		virtual Earendil::Result<FenceStatus, std::string> WaitValueReached(std::chrono::milliseconds TimeoutMilliseconds) = 0;
		virtual Earendil::Event<ICountingFence&, std::size_t> GetOnValueReachedEvent() = 0;

		virtual Earendil::EmptyResult<std::string> SignalFromCPU() = 0;
		virtual Earendil::Result<bool, std::string> IsCurrentlyReached() = 0;
	};

	// Synchronization operations (barriers and fence signal/wait) should be made into commands : DONE
	// Maybe IBinaryFence shouldn't be exposed
	// Maybe add a simplified usage on ICommandList : a InsertExecutionSyncPoint() method which returns a SyncPoint
	// Which can be "waited for" using another method CPUWaitForSyncPoint(DependencySyncPointID)
	// This would just be a simplified wrapper over a ICountingFence (fence/timeline semaphore), while still exposing it
	// Each queue would have a fence, used for that, with an incremented counter
	// 
	// DONE (API side)
	// 
	// We also need to support and anticipate for GPU fence barriers (D3D12 preview) : a barrier, which upon execution, will signal a fence OR a barrier which will wait for a fence to be signaled with a specific value before executing a barrier
	// We need to support split barriers, maybe through a dependency ID :
	// SynchronizationToken token =
	// BeginSynchronization(dep);
	// work
	// EndSynchronization(token);
	// And a AddSynchronization for non split barriers
}

#endif // EARENDIL_CORE_GRAPHICS_SYNCHRONIZATION_FENCE_H