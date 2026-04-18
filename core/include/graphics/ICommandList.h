#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMAND_LIST_H
#define EARENDIL_CORE_GRAPHICS_COMMAND_LIST_H

namespace Earendil::Graphics
{
	/**
	 * Unreal Engine equivalent : FRHICommandListBase, FRHIComputeCommandList, FRHICommandList, FRHICommandListImmediate, FD3D12CommandList
	 * D3D : ID3D12CommandList
	 * D3D : ID3D12GraphicsCommandList pre Windows 1703 (requirement)
	 * D3D : ID3D12GraphicsCommandList1 pre Windows 1709 (requirement
	 * D3D : ID3D12GraphicsCommandList2 afterwards
	 * D3D : ID3D12GraphicsCommandList3
	 * D3D : ID3D12GraphicsCommandList4 (DXR, Render Passes)
	 * D3D : ID3D12GraphicsCommandList5 (VRS)
	 * D3D : ID3D12GraphicsCommandList6
	 * D3D : ID3D12GraphicsCommandList7
	 * Vulkan : CommandBuffer
	 * NVidia NRI : https://github.com/NVIDIA-RTX/NRI/blob/main/Source/D3D12/CommandBufferD3D12.h
	 */
	class ICommandList
	{

	};
}

#endif // EARENDIL_CORE_GRAPHICS_COMMAND_LIST_H