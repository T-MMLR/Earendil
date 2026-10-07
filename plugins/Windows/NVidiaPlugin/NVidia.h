#pragma once

#ifndef EARENDIL_PLUGINS_NVIDIA_H
#define EARENDIL_PLUGINS_NVIDIA_H

#include <plugin/IPlugin.h>

#include <memory> // std::unique_ptr

#include <nvapi.h> // NvEventHandle, NVAPI_DEFAULT_HANDLE

namespace Earendil::Graphics
{
	class NVidiaDisplayManagementService;
}

// TODO : must read https://developer.nvidia.com/reading-between-threads-shader-intrinsics
// Integrate using : https://developer.nvidia.com/blog/unlocking-gpu-intrinsics-in-hlsl

class NVidia final : public Earendil::Plugin::IPlugin
{
public:
	// Needs to be defined in the .cpp where the definition of NVidiaDisplayManagementService is available for std::unique_ptr default deleter
	virtual ~NVidia() noexcept override;
	virtual void OnLoad() noexcept override;

	virtual void OnUnload() noexcept override;

	Earendil::Graphics::NVidiaDisplayManagementService* GetDisplayManagementService();

private:
	std::unique_ptr<Earendil::Graphics::NVidiaDisplayManagementService> ServiceInstance{ nullptr };
	::NvEventHandle EventOutputModeChangeHandle{ NVAPI_DEFAULT_HANDLE };
	::NvEventHandle EventColorimetryChangeHandle{ NVAPI_DEFAULT_HANDLE };
};

#endif // EARENDIL_PLUGINS_NVIDIA_H