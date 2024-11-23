#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_OUTPUT_DEVICE_H
#define EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_OUTPUT_DEVICE_H

#include <graphics/IGraphicsOutputDevice.h> // IGraphicsOutputDevice


namespace Earendil::D3D12GAL
{
	class DXGIOutputDevice final : public Earendil::Graphics::IGraphicsOutputDevice
	{
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_OUTPUT_DEVICE_H