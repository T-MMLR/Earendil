#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_LIST_H
#define EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_LIST_H

#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT
#include <common/Logger.h> // LOG_ERROR, LOG_ERROR_BREAK, LOG_WARN
#include <common/Utils_Windows.h> // GetLastErrorCodeString
#include <graphics/commands/ICommandList.h>
#include <graphics/GraphicsDeviceFeature.h> // GraphicsFeature
#include <graphics/IGraphicsDevice.h> // IGraphicsDevice for D3D12GraphicsLogicalDevice.h (forward declaration)
#include <graphics/resources/ResourceManager.h> // ResourceManager for IGraphicsLogicalDevice.h (forward declaration)
#include <graphics/commands/types/CommandInsertDebugMarker.h> // CommandInsertDebugMarker


#include <concepts> // std::derived_from
#include <type_traits> // std::is_same_v

#include <common/IncludeBeforeWindowsHeaders.h>

#include <directx/d3d12.h> // ID3D12CommandAllocator

#include <wrl.h> // ComPtr

#include "D3D12CommandBufferAllocator.h" // D3D12CommandBufferAllocator
#include "../D3D12Utils.h" // GetCommandListTypeByDomainRestriction, SubResourceRangeToD3D12ValueTruncated, SubResourceRangeToD3D12_BARRIER_SUBRESOURCE_RANGE
#include "../D3D12GraphicsLogicalDevice.h" // D3D12GraphicsLogicalDevice
#include "../DXGI/DXGIGraphicsDevice.h" // DXGIGraphicsDevice

using Microsoft::WRL::ComPtr;

namespace Earendil::D3D12GAL
{
	// Two ways to use :
	// - If in immediate mode, create the D3D12 command list right away, when opening, and execute commands immediately
	// - If in non-immediate mode, lazily create the D3D2 command list when closing
	/**
	 * @brief Abstract class, CRTP/mixin approach.
	 * @tparam T Command list interface (IDirectCommandList or IBundledCommandList but not the base interface ICommandList directly)
	 * Holds a ID3D12GraphicsCommandList (upto ID3D12GraphicsCommandList10)
	 */
	template<typename T> requires std::derived_from<T, Earendil::Graphics::ICommandList> && (!std::is_same_v<T, Earendil::Graphics::ICommandList>)
	class D3D12CommandListCommon : public T
	{
	public:
		// We need the initial allocator in case we can't call ID3D12Device::CreateCommnadList1 (which doesn't need an allocator)
		explicit D3D12CommandListCommon(D3D12GraphicsLogicalDevice& Device, D3D12CommandBufferAllocator& InitialAllocator, bool ImmediateExecution, bool AllowProfilingMarkers, std::underlying_type_t<Earendil::Graphics::ExecutionDomain> OptionalDomainRestriction/* = std::to_underlying(ExecutionDomain::NONE)*/) noexcept;

		ID3D12GraphicsCommandList *GetD3D12CommandList();
		ID3D12CommandAllocator *GetD3D12CommandAllocator();

	protected:
		virtual bool SupportsCommandTypeImpl(Earendil::Graphics::CommandID ID) const override;
		virtual void ExecuteCommandPacketImpl(Earendil::Graphics::CommandID ID, std::span<const std::byte> PacketData) override;
		virtual void ExecuteResourceDependencyImpl(const Earendil::Graphics::Dependency& ResourceDependency) override;
		virtual void BeginImpl() override;
		virtual void PreCloseImpl() override;
		virtual void PostCloseImpl() override;

		void InitializeD3D12CommandList(::D3D12_COMMAND_LIST_TYPE Type);
		// Creates (or recreates if the type differs) the D3D12 command list and resets it to the recording state
		void PrepareForRecording(::D3D12_COMMAND_LIST_TYPE Type);

		// Not static : GetCommandListType is a virtual member function
		[[nodiscard]] ::D3D12_COMMAND_LIST_TYPE ResolveD3D12CommandListType(std::underlying_type_t<Earendil::Graphics::ExecutionDomain> Domains) const noexcept;

		// Seam for future allocator pooling : for now, only validates the allocator given at construction. Returns nullptr if the types don't match.
		[[nodiscard]] D3D12CommandBufferAllocator *GetAllocatorForType(::D3D12_COMMAND_LIST_TYPE Type) const noexcept;

	public:
		static constexpr const char *const D3D12_COMMAND_LOGGER{ "LogD3D12Commands" };

	protected:
		D3D12GraphicsLogicalDevice *OwnerDevice{ nullptr };
		D3D12CommandBufferAllocator *CurrentCommandBufferAllocator{ nullptr };
		::ComPtr<ID3D12GraphicsCommandList> CommandList{ nullptr };
	};

	class D3D12DirectCommandList : public D3D12CommandListCommon<Earendil::Graphics::IDirectCommandList>
	{
	public:
		explicit D3D12DirectCommandList(D3D12GraphicsLogicalDevice& Device, D3D12CommandBufferAllocator& InitialAllocator, bool ImmediateExecution, bool AllowProfilingMarkers, std::underlying_type_t<Earendil::Graphics::ExecutionDomain> OptionalDomainRestriction/* = std::to_underlying(ExecutionDomain::NONE)*/) noexcept;

		void ExecuteBundledCommandList(Earendil::Graphics::IBundledCommandList *TargetCommandList) override;
	};

	class D3D12BundledCommandList : public D3D12CommandListCommon<Earendil::Graphics::IBundledCommandList>
	{
	public:
		explicit D3D12BundledCommandList(D3D12GraphicsLogicalDevice& Device, D3D12CommandBufferAllocator& InitialAllocator, bool ImmediateExecution, bool AllowProfilingMarkers, std::underlying_type_t<Earendil::Graphics::ExecutionDomain> OptionalDomainRestriction/* = std::to_underlying(ExecutionDomain::NONE)*/) noexcept;
	};

	template<typename T> requires std::derived_from<T, Earendil::Graphics::ICommandList> && (!std::is_same_v<T, Earendil::Graphics::ICommandList>)
	inline D3D12CommandListCommon<T>::D3D12CommandListCommon(D3D12GraphicsLogicalDevice& Device, D3D12CommandBufferAllocator& InitialAllocator, bool ImmediateExecution, bool AllowProfilingMarkers, std::underlying_type_t<Earendil::Graphics::ExecutionDomain> OptionalDomainRestriction) noexcept : T{ ImmediateExecution, AllowProfilingMarkers, OptionalDomainRestriction }, OwnerDevice { &Device }, CurrentCommandBufferAllocator{ &InitialAllocator }
	{
		// CreateCommandList creates a command list from an ID3D12CommandAllocator, in an initial recording state (it needs a ID3D12CommandAllocator and optionally an initial PSO).
		// CreateCommandList1 creates a command list in a closed state, very minimal overhead. You then manually call Reset (passing in the ID3D12CommandAllocator).
		// We should favor that second approach that sets the command list in a lighter state, only passing the command allocator when starting recording.

		// If the translation is clunky, error-prone, switch to a registry based system, like resources with callbacks for support querying, translation, etc...

		if (T::IsImmediate())
		{
			// If in immediate execution mode, the execution domain must be provided at creation time, so that the D3D12 command list can be created
			InitializeD3D12CommandList(ResolveD3D12CommandListType(OptionalDomainRestriction));
			ASSERT_N_EQUAL(CommandList, nullptr);
		}
		else
		{
			// Unknown command list type for now, will be obtained from the usage flag on close
			CommandList = nullptr;
		}
	}

	template<typename T> requires std::derived_from<T, Earendil::Graphics::ICommandList> && (!std::is_same_v<T, Earendil::Graphics::ICommandList>)
	inline ID3D12GraphicsCommandList* D3D12CommandListCommon<T>::GetD3D12CommandList()
	{
		return CommandList.Get();
	}

	template<typename T> requires std::derived_from<T, Earendil::Graphics::ICommandList> && (!std::is_same_v<T, Earendil::Graphics::ICommandList>)
	inline ID3D12CommandAllocator* D3D12CommandListCommon<T>::GetD3D12CommandAllocator()
	{
		if (!CurrentCommandBufferAllocator)
		{
			return nullptr;
		}
		ASSERT_N_EQUAL(CurrentCommandBufferAllocator->GetD3D12CommandAllocator(), nullptr);
		return CurrentCommandBufferAllocator->GetD3D12CommandAllocator();
	}

	template<typename T> requires std::derived_from<T, Earendil::Graphics::ICommandList> && (!std::is_same_v<T, Earendil::Graphics::ICommandList>)
	inline bool D3D12CommandListCommon<T>::SupportsCommandTypeImpl(Earendil::Graphics::CommandID ID) const
	{
		using namespace Earendil::Graphics::Commands;

		// No need to check for execution domain restrictions as it was already checked in the caller method (parameterless ICommandList::SupportCommandType)
		switch (ID)
		{
		case CommandInsertDebugMarker::TypeID:
			return true;
		default:
			return false;
		}
		return false;
	}

	template<typename T> requires std::derived_from<T, Earendil::Graphics::ICommandList> && (!std::is_same_v<T, Earendil::Graphics::ICommandList>)
		inline void D3D12CommandListCommon<T>::ExecuteCommandPacketImpl(Earendil::Graphics::CommandID ID, std::span<const std::byte> PacketData)
	{
		using namespace Earendil::Graphics::Commands;

		ASSERT(!PacketData.empty());
		ASSERT_N_EQUAL(PacketData.data(), nullptr);
		ASSERT_N_EQUAL(CommandList, nullptr);
		// If we are in immediate execution mode, then the D3D12 command list must have been created in the constructor
		// If we are in non-immediate (deferred) execution mode, then the D3D12 command list must have been created in the first ExecuteCommandPacketImpl call

		// A switch statement is compiled down to a jump table, making the execution very fast and avoiding the slowness of virtual functions
		switch (ID)
		{
		case CommandInsertDebugMarker::TypeID:
		{
			ASSERT(PacketData.size_bytes() == sizeof(CommandInsertDebugMarker));
			const CommandInsertDebugMarker *insert_debug_marker{ reinterpret_cast<const CommandInsertDebugMarker *>(PacketData.data()) };
			CommandList->SetMarker(0u, insert_debug_marker->NonOwningData.data(), static_cast<::UINT>(insert_debug_marker->NonOwningData.size()));
			break;
		}
		default:
			LOG_ERROR_BREAK(D3D12_COMMAND_LOGGER, "Can not execute command of type {}, this should be caught by CommonSupportsCommandType.", ID);
			return;
		}
	}

	template<typename T> requires std::derived_from<T, Earendil::Graphics::ICommandList> && (!std::is_same_v<T, Earendil::Graphics::ICommandList>)
		inline void D3D12CommandListCommon<T>::ExecuteResourceDependencyImpl(const Earendil::Graphics::Dependency &ResourceDependency)
	{
		ASSERT_N_EQUAL(OwnerDevice, nullptr);

		const bool has_resource{ ResourceDependency.Resource.IsValid() };

		// The Resource field is allowed to be unset for GLOBAL barriers. If set, check that the resource identified by this handle exists.
		if (has_resource && !OwnerDevice->GetResourceManager().HasResource(ResourceDependency.Resource))
		{
			LOG_ERROR_BREAK(D3D12_COMMAND_LOGGER, "Tried to insert a dependency on non-existing resource of type {}.", ResourceDependency.Resource.ResourceTypeID.ToString());
			return;
		}

		ASSERT_N_EQUAL(CommandList, nullptr);
		// If we are in immediate execution mode, then the D3D12 command list must have been created in the constructor
		// If we are in non-immediate (deferred) execution mode, then the D3D12 command list must have been created in the first ExecuteCommandPacketImpl call

		DXGIGraphicsDevice &dxgi_device{ dynamic_cast<DXGIGraphicsDevice &>(OwnerDevice->GetUnderlyingGraphicsDevice()) };

		if (ResourceDependency.IsSplit())
		{
			const Earendil::Graphics::GraphicsFeature<bool> &supports_split_dependency{ dxgi_device.GetDeviceFeatures().SupportsSplitResourceBarriers };
			// Check feature support for split barriers
			if (!supports_split_dependency.IsSet() || !supports_split_dependency.GetValue())
			{
				// Not supported, maybe only execute the END part, which is equivalent to the FULL mode
				if (ResourceDependency.IsSplitBegin())
				{
					LOG_WARN(D3D12_COMMAND_LOGGER, "Split resource dependency BEGIN found. Since split dependencies/barriers are not supported, only the matching END dependency will be executed.");
					return;
				}
			}
		}

		const bool enhanced_barriers{ dxgi_device.SupportsEnhancedBarriers() };

		if (enhanced_barriers)
		{
			// Now we need to identify the type of barrier needed : TEXTURE, BUFFER or GLOBAL (which is just the case where there is no associated resource)
			if (!has_resource)
			{
				// GLOBAL barrier

				::D3D12_GLOBAL_BARRIER global_barrier{
					.SyncBefore = {},
					.SyncAfter = {},
					.AccessBefore = {},
					.AccessAfter = {},
				};
			}
			else
			{
				if (OwnerDevice->GetResourceManager().IsResourceOfType(ResourceDependency.Resource, Earendil::Graphics::Resources::ResourceKind::TEXTURE))
				{
					// TEXTURE
				}
				else
				{
					// BUFFER
				}

				if (SubResourceRangeToD3D12ValueTruncated(ResourceDependency.SubResource))
				{
					LOG_WARN(D3D12_COMMAND_LOGGER, "A subresource range will be truncated when converting between platform agnostic wrapper and D3D12_BARRIER_SUBRESOURCE_RANGE.");
				}
				::D3D12_BARRIER_SUBRESOURCE_RANGE subresource{ SubResourceRangeToD3D12_BARRIER_SUBRESOURCE_RANGE(ResourceDependency.SubResource) }; 

				// If texture and target usage is RENDER_TARGET or depth/stencil attachment, add an automatic discard with D3D12_TEXTURE_BARRIER_FLAG_DISCARD
			}
		}
		// CommandList->ResourceBarrier()
	}

	template<typename T> requires std::derived_from<T, Earendil::Graphics::ICommandList> && (!std::is_same_v<T, Earendil::Graphics::ICommandList>)
	inline void D3D12CommandListCommon<T>::BeginImpl()
	{
		if (T::IsImmediate())
		{
			// Created in the constructor, the type is already known
			ASSERT_N_EQUAL(CommandList, nullptr);
			PrepareForRecording(CommandList->GetType());
		}
		// If non-immediate/deferred command list, do nothing, the D3D12 command list will be created and reset in PreCloseImpl
	}

	template<typename T> requires std::derived_from<T, Earendil::Graphics::ICommandList> && (!std::is_same_v<T, Earendil::Graphics::ICommandList>)
	inline void D3D12CommandListCommon<T>::PreCloseImpl()
	{
		if (T::IsImmediate())
		{
			ASSERT_N_EQUAL(CommandList, nullptr);
			return;
		}

		// The translation of all commands happens in ICommandList::Close, right after this call : the D3D12 command list must be created and recording here
		// In non-immediate/deferred execution mode, the execution domain is obtained from the recorded commands (can be NONE)
		PrepareForRecording(ResolveD3D12CommandListType(T::GetRecordedExecutionDomains()));
	}

	template<typename T> requires std::derived_from<T, Earendil::Graphics::ICommandList> && (!std::is_same_v<T, Earendil::Graphics::ICommandList>)
	inline void D3D12CommandListCommon<T>::PostCloseImpl()
	{
		// This is called AFTER translating all commands, in the case of a non-immediate/deferred execution mode, where the D3D12 command list must have been created
		// The only case where CommandList will be nullptr is if no commands were recorded, in which case I still need to decide what to do

		// Now, whether we are in immediate or non-immediate/deferred execution mode, the D3D12 command list should be created, opened and valid.
		ASSERT_N_EQUAL(CommandList, nullptr);

		if (FAILED(CommandList->Close()))
		{
			LOG_ERROR_BREAK(D3D12_COMMAND_LOGGER, "Could not close command list : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
	}

	template<typename T> requires std::derived_from<T, Earendil::Graphics::ICommandList> && (!std::is_same_v<T, Earendil::Graphics::ICommandList>)
	inline void D3D12CommandListCommon<T>::InitializeD3D12CommandList(::D3D12_COMMAND_LIST_TYPE Type)
	{
		using namespace Earendil::Graphics;

		ASSERT_N_EQUAL(OwnerDevice, nullptr);
		ASSERT_N_EQUAL(Type, ::D3D12_COMMAND_LIST_TYPE_NONE);

		constexpr ::UINT NODE_0{ 0u };

		::ComPtr<ID3D12Device4> device_4{ nullptr };
		if (SUCCEEDED(OwnerDevice->GetD3D12Device()->QueryInterface(IID_PPV_ARGS(device_4.GetAddressOf()))))
		{
			// Creates a command list in the closed state, without an initial command allocator (which needs later to be initialized with ID3D12GraphicsCommandList::Reset)
			// No flags are available
			if (FAILED(device_4->CreateCommandList1(NODE_0, Type, ::D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(CommandList.GetAddressOf()))))
			{
				// Log error and continue
				LOG_ERROR(D3D12_COMMAND_LOGGER, "Could not create closed command list using ID3D12Device4 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			}
		}

		// If ID3D12Device4 is not available or CreateCommandList1 didn't succeed, fallback to ID3D12Device::CreateCommandList
		if (!CommandList)
		{
			// CreateCommandList needs an allocator of the same type as the command list
			D3D12CommandBufferAllocator *const allocator{ GetAllocatorForType(Type) };
			if (!allocator)
			{
				LOG_ERROR_BREAK(D3D12_COMMAND_LOGGER, "Could not create command list of type {} : no command allocator of that type is available.", std::to_underlying(Type));
				return;
			}
			// The initial PSO is optional. If nullptr, the D3D12 runtime will create a dummy PSO, which shouldn't be a noticeable overhead for direct command lists.
			// For bundle command lists, we should try to pass a small, reusable PSO, because the cost of creating that default one will be higher (relatively, given that bundle command lists are generally smaller)
			if (FAILED(OwnerDevice->GetD3D12Device()->CreateCommandList(NODE_0, Type, allocator->GetD3D12CommandAllocator(), /* initial PSO */ nullptr, IID_PPV_ARGS(CommandList.GetAddressOf()))))
			{
				LOG_ERROR_BREAK(D3D12_COMMAND_LOGGER, "Could not create command list using ID3D12Device : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			}
			else
			{
				// The CommandList starts in an initial recording state, close it to match the library requirements and the ID3D12Device4::CreateCommandList1 logic
				if (FAILED(CommandList->Close()))
				{
					LOG_ERROR_BREAK(D3D12_COMMAND_LOGGER, "Could not close command list to set correct initial state : '{}'.", Earendil::Windows::GetLastErrorCodeString());
				}
			}
		}
	}

	template<typename T> requires std::derived_from<T, Earendil::Graphics::ICommandList> && (!std::is_same_v<T, Earendil::Graphics::ICommandList>)
	inline void D3D12CommandListCommon<T>::PrepareForRecording(::D3D12_COMMAND_LIST_TYPE Type)
	{
		ASSERT_N_EQUAL(Type, ::D3D12_COMMAND_LIST_TYPE_NONE);

		// The allocator must have the same type as the command list, or Reset fails with E_INVALIDARG
		D3D12CommandBufferAllocator *const allocator{ GetAllocatorForType(Type) };
		if (!allocator)
		{
			// PreCloseImpl/BeginImpl can't report failure : the following translation will trip the CommandList asserts
			LOG_ERROR_BREAK(D3D12_COMMAND_LOGGER, "Commands require a command list of type {}, but no command allocator of that type is available.", std::to_underlying(Type));
			return;
		}

		// A D3D12 list's type is fixed at creation
		if (!CommandList || CommandList->GetType() != Type)
		{
			CommandList = nullptr;
			InitializeD3D12CommandList(Type);
		}

		if (!CommandList)
		{
			return; // Error already logged by InitializeD3D12CommandList
		}

		// Reset works on both direct and bundle command lists. The list must be in closed state.
		// nullptr PSO will cause the D3D12 runtime to create a default PSO
		if (FAILED(CommandList->Reset(allocator->GetD3D12CommandAllocator(), /* initial PSO */ nullptr)))
		{
			LOG_ERROR_BREAK(D3D12_COMMAND_LOGGER, "Could not reset command list to recording state : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
	}

	template<typename T> requires std::derived_from<T, Earendil::Graphics::ICommandList> && (!std::is_same_v<T, Earendil::Graphics::ICommandList>)
	inline ::D3D12_COMMAND_LIST_TYPE D3D12CommandListCommon<T>::ResolveD3D12CommandListType(std::underlying_type_t<Earendil::Graphics::ExecutionDomain> Domains) const noexcept
	{
		return T::GetCommandListType() == Earendil::Graphics::CommandListType::BUNDLE
			? ::D3D12_COMMAND_LIST_TYPE_BUNDLE
			: GetCommandListTypeByDomainRestriction(Domains);
	}

	template<typename T> requires std::derived_from<T, Earendil::Graphics::ICommandList> && (!std::is_same_v<T, Earendil::Graphics::ICommandList>)
	inline D3D12CommandBufferAllocator *D3D12CommandListCommon<T>::GetAllocatorForType(::D3D12_COMMAND_LIST_TYPE Type) const noexcept
	{
		if (!CurrentCommandBufferAllocator || CurrentCommandBufferAllocator->GetType() != Type)
		{
			return nullptr;
		}
		return CurrentCommandBufferAllocator;
	}
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_LIST_H