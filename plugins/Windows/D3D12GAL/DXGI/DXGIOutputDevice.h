#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_OUTPUT_DEVICE_H
#define EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_OUTPUT_DEVICE_H

#include <graphics/IGraphicsOutputDevice.h> // IGraphicsOutputDevice
#include <graphics/IGraphicsDevice.h> // IGraphicsDevice

#include <memory> // std::weak_ptr

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif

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
		explicit DXGIOutputDevice(Microsoft::WRL::ComPtr<IDXGIOutput> Output, const Earendil::Graphics::IGraphicsDevice& GraphicsDevice);

		// Inherited via IGraphicsOutputDevice
		[[nodiscard]] std::string GetName() const override;
		[[nodiscard]] std::string GetUniqueId() const override;
		[[nodiscard]] Earendil::Graphics::MonitorHandle GetConnectedMonitorHandle() const override;
		[[nodiscard]] Earendil::Graphics::MonitorRotation GetMonitorRotation() const override;
		void WaitForVBlank() const override;
		[[nodiscard]] bool SupportsHardwareMultiplaneOverlayComposition(std::optional<Earendil::Graphics::ResourceFormat> QueryFormat) const override;
		[[nodiscard]] std::optional<Earendil::Graphics::DesktopRect> GetDesktopRect() const override;
		[[nodiscard]] bool IsCurrentlyActive() const override;
		[[nodiscard]] std::vector<Earendil::Graphics::DisplayMode> GetAllSupportedDisplayModes(Earendil::Graphics::ResourceFormat Format) const override;
		[[nodiscard]] Earendil::Result<Earendil::Graphics::DisplayMode, std::string> GetMatchingSupportedMode(const Earendil::Graphics::DisplayMode& Mode) const override;
		[[nodiscard]] Earendil::Result<Earendil::Graphics::DisplayMode, std::string> GetBestSupportedDisplayMode(Earendil::Graphics::ResourceFormat Format) const override;

		// Colorimetry and HDR related methods
		Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> GetDisplayColorimetry() const override;
		[[nodiscard]] bool IsHDRDisplaySupported(Earendil::Graphics::HDRStandard HDRMode) const override;
		[[nodiscard]] std::vector<Earendil::Graphics::HDRStandard> GetSupportedHDRStandards() const override;
		void SetDisplayColorimetry(const Earendil::Graphics::DisplayColorProperties& Properties) override;


		[[nodiscard]] Microsoft::WRL::ComPtr<IDXGIOutput> GetDXGIOutput() const;
		[[nodiscard]] bool IsCurrentlyInHDRMode() const;
	private:
		/**
		 * @brief Initializes the static output properties which won't change at runtime.
		 */
		void InitializeOutputProperties();

		/**
		 * General getter, used in InitializeOutputProperties to cache the return value to SupportsMPOHardwareComposition.
		 * Performs a coarse test, doesn't check in detail for support for a specific format or color space.
		 * Only available on DXGI1.2 and above, otherwise returns false.
		 * 
		 * Uses IDXGIOutput2::SupportsOverlays : Checks whether the output supports multiplane overlays (MPO) at all
		 * 
		 * Other related methods :
		 * IDXGIOutput3::CheckOverlaySupport : Checks whether the output supports MPO (and scaling) for a specific format
		 * - DXGI_OVERLAY_SUPPORT_FLAG_DIRECT : MPO is supported for this format, 1:1 display resolution
		 * - DXGI_OVERLAY_SUPPORT_FLAG_SCALING : MPO is supported for this format, with scaling/stretching if resolutions not matching
		 * IDXGIOutput4::CheckOverlayColorSpaceSupport : Checks whether the output supports MPO (and scaling) for a specific format and display color space
		 * 
		 * Here, we only need SupportsOverlay to determine general/coarse MPO support
		 * The method SupportsHardwareMultiplaneOverlayComposition will use this if no query parameters are given
		 * Otherwise, it will use CheckOverlaySupport/CheckOverlayColorSpaceSupport for more precise support information
		 * 
		 * @return 
		 */
		[[nodiscard]] bool DXGIOutputSupportsHardwareMultiplaneOverlay() const;


	private:
		Microsoft::WRL::ComPtr<IDXGIOutput> Output{ nullptr };
		// We can guarantee that this will outlive the current instance
		// Ideally, we could still store as a std::weak_ptr
		const Earendil::Graphics::IGraphicsDevice& GraphicsDevice;

		/**
		 * @brief This is the user friendly name, usually the display name and model.
		 */
		std::string OutputUserFriendlyName{};
		/**
		 * @brief This is a windows display path, like \\.\DISPLAY1
		 */
		std::string OutputUniqueID{};
		Earendil::Graphics::DesktopRect OutputDesktopRect;
		bool Active{ false };
		// Cached windows monitor handle, will become invalid after WM_DISPLAYCHANGE is received
		// Can be nullptr if no monitor is connected to the GPU (headless rendering), disabled from the OS settings, or when using WARP or reference software rasterizer (the virtual output has no HMONITOR valid value)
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