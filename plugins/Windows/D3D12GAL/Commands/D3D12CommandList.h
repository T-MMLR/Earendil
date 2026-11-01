#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_LIST_H
#define EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_LIST_H

#include <common/IncludeBeforeWindowsHeaders.h>
#include <graphics/commands/ICommandList.h>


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
		// TODO : if not immediate execution, create the actual command list on close, after translation and infer the D3D12_COMMAND_LIST_TYPE from the actual execution domains
		// We need the initial allocator in case we can't call ID3D12Device::CreateCommndList1
		explicit D3D12CommandListCommon(ID3D12Device& Device, D3D12CommandBufferAllocator& InitialAllocator, ::D3D12_COMMAND_LIST_TYPE D3D12Type, Earendil::Graphics::CommandListType Type) noexcept;

		bool CommonSupportsCommandType(const Earendil::Graphics::CommandID& ID, Earendil::Graphics::CommandListType Type) const;
		void ExecuteCommandPacketImpl(const Earendil::Graphics::CommandID& ID, const void *PacketData);
		void CommonOnBegin();
		void CommonOnClose();


		ID3D12GraphicsCommandList *GetD3D12CommandList();
		ID3D12CommandAllocator *GetD3D12CommandAllocator();
		void CreateD3D12CommandList();

	public:
		static constexpr const char *const D3D12_COMMAND_LOGGER{ "LogD3D12Commands" };

	private:
		ID3D12Device *OwnerDevice{ nullptr };
		D3D12CommandBufferAllocator *CurrentCommandBufferAllocator{ nullptr };
		::D3D12_COMMAND_LIST_TYPE D3D12Type{ ::D3D12_COMMAND_LIST_TYPE_NONE };
		Earendil::Graphics::CommandListType Type;
		::ComPtr<ID3D12GraphicsCommandList> CommandList{ nullptr };
	};

	class D3D12DirectCommandList : public D3D12CommandListCommon, public Earendil::Graphics::IDirectCommandList
	{
	public:
		explicit D3D12DirectCommandList(ID3D12Device& Device, D3D12CommandBufferAllocator& InitialAllocator, ::D3D12_COMMAND_LIST_TYPE D3D12Type, bool ImmediateExecution, bool ProfilingMarkers, std::underlying_type_t<Earendil::Graphics::ExecutionDomain> DomainRestrictionMask) noexcept;

		bool SupportsCommandTypeImpl(const Earendil::Graphics::CommandID& ID) const override;
		void ExecuteCommandPacketImpl(const Earendil::Graphics::CommandID& ID, std::span<const std::byte> PacketData) override;
		void BeginImpl() override;
		void CloseImpl() override;
		void ExecuteBundledCommandList(Earendil::Graphics::IBundledCommandList *TargetCommandList) override;
	};

	class D3D12BundledCommandList : public D3D12CommandListCommon, public Earendil::Graphics::IBundledCommandList
	{
	public:
		explicit D3D12BundledCommandList(ID3D12Device& Device, D3D12CommandBufferAllocator& InitialAllocator, bool ImmediateExecution, bool ProfilingMarkers, std::underlying_type_t<Earendil::Graphics::ExecutionDomain> DomainRestrictionMask) noexcept;

		bool SupportsCommandTypeImpl(const Earendil::Graphics::CommandID& ID) const override;
		void ExecuteCommandPacketImpl(const Earendil::Graphics::CommandID& ID, std::span<const std::byte> PacketData) override;
		void BeginImpl() override;
		void CloseImpl() override;
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_COMMANDS_D3D12_COMMAND_LIST_H