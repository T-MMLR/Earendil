#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_DXGI_DXGI_CONSTANTS_H
#define EARENDIL_PLUGINS_D3D12_GAL_DXGI_DXGI_CONSTANTS_H

namespace Earendil::D3D12GAL::DXGIConstants
{
	constexpr inline const char *const DXGI_LOGGER{ "LogDXGI" };	

	/**
	 * @brief An enum of known VendorId values (for DXGI). These are actually common to many other graphics APIs
	 * but we have no guarantee.
	 * Derives from ::UINT beause it is the type used in DXGI_ADAPTER_DESC.
	 */
	enum class KnownDXGIVendorId : ::UINT
	{
		AMD = 0x1002,
		NVIDIA = 0x10DE,
		INTEL = 0x8086,
		MICROSOFT = 0x1414,
		ARM = 0x13B5,
		BROADCOM = 0x14E4,
		QUALCOMM = 0x5143,
		APPLE = 0x106B
	};

	/**
	 * @brief DeviceId of Microsoft Basic Render Driver.
	 */
	constexpr inline ::UINT DEVICE_ID_MICROSOFT_BASIC_RENDER_DRIVER{ 0x8C };
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_DXGI_DXGI_CONSTANTS_H