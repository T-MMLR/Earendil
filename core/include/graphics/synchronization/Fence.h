#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_SYNCHRONIZATION_FENCE_H
#define EARENDIL_CORE_GRAPHICS_SYNCHRONIZATION_FENCE_H

#include <common/Result.h> // Result, EmptyResult
#include <common/event/Event.h> // Event
#include <common/DebugName.h> // DebugName

#include <string> // std::string
#include <cstddef> // std::size_t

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
}

#endif // EARENDIL_CORE_GRAPHICS_SYNCHRONIZATION_FENCE_H