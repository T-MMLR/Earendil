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

namespace Earendil::Graphics
{
	enum class FenceStatus
	{
		NOT_REACHED,
		SIGNALED_REACHED,
		TIMEOUT
	};

	class ICounterFence : public Earendil::DebugName
	{
	public:
		virtual Earendil::Result<FenceStatus, std::string> WaitForeverUntilDeviceRemoved() = 0;
		virtual Earendil::Result<FenceStatus, std::string> WaitValueReached(std::size_t Value) = 0;
		virtual Earendil::Result<FenceStatus, std::string> WaitValueReached(std::size_t Value, std::size_t TimeoutMilliseconds) = 0;
		virtual Earendil::Event<ICounterFence&, std::size_t> GetOnValueReachedEvent() = 0;

		virtual Earendil::EmptyResult<std::string> SignalFromCPU(std::size_t Value) = 0;
		virtual Earendil::Result<std::size_t, std::string> GetCurrentReachedCounter() = 0;
	};

	class SyncPoint
	{
	public:
		std::weak_ptr<ICounterFence> Fence;
		std::size_t Value;

	public:
		// Add utility methods : IsCurrentlyReached, SignalFromCPU, WaitCPU
	};

	class CommandSubmissionSync
	{
	public:
		// Non-owning view
		std::span<SyncPoint> WaitBeforeSyncs;
		// Non-owning view
		std::span<SyncPoint> AfterExecuteSyncs;
	};

	/**
	 * @brief Can be implemented the same way as an ICounterFence under the hood.
	 */
	class IBinaryFence : public Earendil::DebugName
	{
		virtual Earendil::Result<FenceStatus, std::string> WaitForeverUntilDeviceRemoved() = 0;
		virtual Earendil::Result<FenceStatus, std::string> WaitValueReached() = 0;
		virtual Earendil::Result<FenceStatus, std::string> WaitValueReached(std::size_t TimeoutMilliseconds) = 0;
		virtual Earendil::Event<ICounterFence&, std::size_t> GetOnValueReachedEvent() = 0;

		virtual Earendil::EmptyResult<std::string> SignalFromCPU() = 0;
		virtual Earendil::Result<bool, std::string> IsCurrentlyReached() = 0;
	};

	// Synchronization operations (barriers and fence signal/wait) should be made into commands : DONE
	// Maybe IBinaryFence shouldn't be exposed
	// Maybe add a simplified usage on ICommandList : a InsertExecutionSyncPoint() method which returns a SyncPoint
	// Which can be "waited for" using another method CPUWaitForSyncPoint(DependencySyncPointID)
	// This would just be a simplified wrapper over a ICounterFence (fence/timeline semaphore), while still exposing it
	// Each queue would have a fence, used for that, with an incremented counter
	// 
	// DONE (API side)
	// 
	// We also need to support and anticipate for fence barriers (D3D12 preview) : a barrier, which upon execution, will signal a fence OR a barrier which will wait for a fence to be signaled with a specific value before executing a barrier
	// We need to support split barriers, maybe through a dependency ID :
	// SynchronizationToken token =
	// BeginSynchronization(dep);
	// work
	// EndSynchronization(token);
	// And a AddSynchronization for non split barriers
}

#endif // EARENDIL_CORE_GRAPHICS_SYNCHRONIZATION_FENCE_H