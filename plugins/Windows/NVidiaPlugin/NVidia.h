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
	~NVidia() override = default;

	virtual void OnLoad() noexcept override;

	virtual void OnUnload() noexcept override;

	Earendil::Graphics::NVidiaDisplayManagementService* GetDisplayManagementService();

private:
	std::unique_ptr<Earendil::Graphics::NVidiaDisplayManagementService> ServiceInstance{ nullptr };
	::NvEventHandle EventOutputModeChangeHandle{ NVAPI_DEFAULT_HANDLE };
	::NvEventHandle EventColorimetryChangeHandle{ NVAPI_DEFAULT_HANDLE };

public:
	static constexpr inline const char* const NVIDIA_LOGGER{ "LogNVidia" };
};

#endif // EARENDIL_PLUGINS_NVIDIA_H