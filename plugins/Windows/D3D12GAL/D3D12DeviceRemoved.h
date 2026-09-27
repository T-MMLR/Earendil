#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_D3D12_DEVICE_REMOVED_H
#define EARENDIL_PLUGINS_D3D12_GAL_D3D12_DEVICE_REMOVED_H

// See : https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12device5-removedevice

// Expose an event (using a fence with value UINT64_MAX) on device remove
// Expose a debug method for removing the device
// Expose a method for logging DRED
// Expose a method for checking the return type of a D3D12 function
// Expose a method IsDeviceRemoved()
// Expose a method for registering a callback in case of device removed


namespace Earendil::D3D12GAL
{
	class D3D12DeviceRemoved
	{

	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_D3D12_DEVICE_REMOVED_H