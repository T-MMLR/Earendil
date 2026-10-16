#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_LIST_H
#define EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_LIST_H

#include <common/IncludeBeforeWindowsHeaders.h>
#include <graphics/commands/ICommandList.h>
#include <graphics/commands/ICommandEncoder.h> // ICommandEncoder


#include <directx/d3d12.h> // ID3D12CommandAllocator

#include <wrl.h> // ComPtr

#include "D3D12CommandBufferAllocator.h" // D3D12CommandBufferAllocator

using Microsoft::WRL::ComPtr;

namespace Earendil::D3D12GAL
{
	/**
	 * @brief Abstract class.
	 * Holds a ID3D12GraphicsCommandList (upto ID3D12GraphicsCommandList10)
	 */
	class D3D12CommandListCommon
	{
	public:
		// We need the initial allocator in case we can't call ID3D12Device::CreateCommndList1
		explicit D3D12CommandListCommon(ID3D12Device& Device, D3D12CommandBufferAllocator& InitialAllocator, Earendil::Graphics::CommandListType Type, Earendil::Graphics::CommandExecutionLaneType Lane, Earendil::Graphics::CommandListExecutionHint Execution) noexcept;

		const Earendil::Graphics::ICommandEncoder *GetCurrentCommandEncoder() const;
		bool CommonSupportsCommandType(const Earendil::Graphics::CommandID& ID, Earendil::Graphics::CommandExecutionLaneType Lane, Earendil::Graphics::CommandListType Type) const;
		void ExecuteCommandPacketImpl(const Earendil::Graphics::CommandID& ID, const void *PacketData);
		void CommonOnBegin(D3D12CommandBufferAllocator& Allocator);
		void CommonOnClose();


		ID3D12GraphicsCommandList *GetD3D12CommandList();
		ID3D12CommandAllocator *GetD3D12CommandAllocator();
		// Available to child classes
		Earendil::Graphics::ICommandEncoder *GetCommandEncoder();

	public:
		static constexpr const char *const D3D12_COMMAND_LOGGER{ "LogD3D12Commands" };

	private:
		Earendil::Graphics::CommandListType Type;
		Earendil::Graphics::CommandListExecutionHint Execution;
		::ComPtr<ID3D12GraphicsCommandList> CommandList{ nullptr };
		D3D12CommandBufferAllocator *CurrentCommandBufferAllocator{ nullptr };
		ID3D12Device *OwnerDevice{ nullptr };
	};

	class D3D12DirectCommandList : public D3D12CommandListCommon, public Earendil::Graphics::IDirectCommandList
	{
	public:
		explicit D3D12DirectCommandList(ID3D12Device& Device, D3D12CommandBufferAllocator& InitialAllocator, bool ImmediateExecution, Earendil::Graphics::CommandExecutionLaneType Lane, Earendil::Graphics::CommandListExecutionHint Execution, bool ProfilingMarkers) noexcept;

		Earendil::Graphics::ICommandEncoder* GetCurrentCommandEncoder() override;
		bool SupportsCommandTypeImpl(const Earendil::Graphics::CommandID& ID) const override;
		void ExecuteCommandPacketImpl(const Earendil::Graphics::CommandID& ID, std::span<const std::byte> PacketData) override;
		void OnBegin(Earendil::Graphics::ICommandEncoder& BackingAllocator) override;
		void OnClose() override;
		void ExecuteBundledCommandList(Earendil::Graphics::IBundledCommandList *TargetCommandList) override;

		// Inherited via IDirectCommandList
		Earendil::Graphics::SyncPoint GetNextGPUSyncPoint() override;
	};

	class D3D12BundledCommandList : public D3D12CommandListCommon, public Earendil::Graphics::IBundledCommandList
	{
	public:
		explicit D3D12BundledCommandList(ID3D12Device& Device, D3D12CommandBufferAllocator& InitialAllocator, bool ImmediateExecution, Earendil::Graphics::CommandExecutionLaneType Lane, Earendil::Graphics::CommandListExecutionHint Execution, bool ProfilingMarkers) noexcept;

		Earendil::Graphics::ICommandEncoder* GetCurrentCommandEncoder() override;
		bool SupportsCommandTypeImpl(const Earendil::Graphics::CommandID& ID) const override;
		void ExecuteCommandPacketImpl(const Earendil::Graphics::CommandID& ID, std::span<const std::byte> PacketData) override;
		void OnBegin(Earendil::Graphics::ICommandEncoder& BackingAllocator) override;
		void OnClose() override;

		// Inherited via IBundledCommandList
		Earendil::Graphics::SyncPoint GetNextGPUSyncPoint() override;
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_LIST_H