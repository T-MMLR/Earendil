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
		[[nodiscard]] std::string GetName() const override;
		[[nodiscard]] Earendil::Graphics::MonitorHandle GetConnectedMonitor() const override;
		[[nodiscard]] Earendil::Graphics::MonitorRotation GetMonitorRotation() const override;
		void WaitForVBlank() const override;
		[[nodiscard]] bool SupportsHardwareMultiplaneOverlayComposition(std::optional<Earendil::Graphics::ResourceFormat> QueryFormat) const override;
		[[nodiscard]] std::optional<Earendil::Graphics::DesktopRect> GetDesktopRect() const override;
		[[nodiscard]] bool IsCurrentlyActive() const override;
		[[nodiscard]] std::vector<Earendil::Graphics::DisplayMode> GetSupportedDisplayModes(Earendil::Graphics::ResourceFormat Format) const override;
		[[nodiscard]] Earendil::Result<Earendil::Graphics::DisplayMode, std::string> GetMatchingSupportedMode(const Earendil::Graphics::DisplayMode& Mode) const override;

		[[nodiscard]] Microsoft::WRL::ComPtr<IDXGIOutput> GetDXGIOutput() const;
	private:
		void InitializeOutputProperties();

	private:
		Microsoft::WRL::ComPtr<IDXGIOutput> Output{ nullptr };
		std::string OutputName{};
		Earendil::Graphics::DesktopRect OutputDesktopRect;
		bool Active{ false };
		Earendil::Graphics::MonitorHandle OutputMonitor{ nullptr };
		Earendil::Graphics::MonitorRotation OutputDisplayRotation{ Earendil::Graphics::MonitorRotation::ROTATION_IDENTITY };
		/**
		 * Generic, coarse test for hardware accelerated composition. Set in InitializeOutputProperties.
		 * SupportsHardwareMultiplaneOverlayComposition will use this cached value if no query parameters are provided or if DXGI3.0 and above isn't supported.
		 */
		bool SupportsMPOHardwareComposition{ false };
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_OUTPUT_DEVICE_H