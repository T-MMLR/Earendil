#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_OUTPUT_DEVICE_H
#define EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_OUTPUT_DEVICE_H

#include <graphics/IGraphicsOutputDevice.h> // IGraphicsOutputDevice

#include <dxgi.h> // IDXGIOutput

#include <wrl/client.h> // ComPtr


namespace Earendil::D3D12GAL
{
	/**
	 * @brief Utility function to convert from a DXGI specific DXGI_MODE_ROTATION to the platform agnostic Earendil::Graphics::MonitorRotation.
	 * @param DXGIRotation DXGI rotation enum value.
	 * @return The corresponding Earendil::Graphics::MonitorRotation enum value. DXGI's "UNSPECIFIED" and "IDENTITY" values both get mapped to "IDENTITY".
	 */
	[[nodiscard]] extern Earendil::Graphics::MonitorRotation DXGIRotationToMonitorRotation(DXGI_MODE_ROTATION DXGIRotation);

	class DXGIOutputDevice final : public Earendil::Graphics::IGraphicsOutputDevice
	{
	public:
		explicit DXGIOutputDevice(Microsoft::WRL::ComPtr<IDXGIOutput> Output);

		// Inherited via IGraphicsOutputDevice
		std::string GetName() const override;
		Earendil::Graphics::MonitorHandle GetConnectedMonitor() const override;
		Earendil::Graphics::MonitorRotation GetMonitorRotation() const override;
		void WaitForVBlank() const override;

	private:
		void InitializeOutputProperties();

	private:
		Microsoft::WRL::ComPtr<IDXGIOutput> Output{ nullptr };
		std::string OutputName{};
		Earendil::Graphics::MonitorHandle OutputMonitor{ nullptr };
		Earendil::Graphics::MonitorRotation OutputDisplayRotation{ Earendil::Graphics::MonitorRotation::ROTATION_IDENTITY };
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_OUTPUT_DEVICE_H