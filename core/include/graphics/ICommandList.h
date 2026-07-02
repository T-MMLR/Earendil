#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMAND_LIST_H
#define EARENDIL_CORE_GRAPHICS_COMMAND_LIST_H

namespace Earendil::Graphics
{
	/**
	 * Unreal Engine equivalent : FRHICommandListBase, FRHIComputeCommandList, FRHICommandList, FRHICommandListImmediate, FD3D12CommandList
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
	 * - A base interface for command executor, which may support several phases (first analyze the command list, optimize, translate and execute each command)
	 */
	class ICommandList
	{
		virtual void Begin() = 0;
		virtual void Close() = 0;
		virtual void Cleanup() = 0;
	};
}

#endif // EARENDIL_CORE_GRAPHICS_COMMAND_LIST_H