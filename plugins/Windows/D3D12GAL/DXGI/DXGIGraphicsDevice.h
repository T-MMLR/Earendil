#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_DEVICE_H
#define EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_DEVICE_H

#include <graphics/IGraphicsDevice.h> // IGraphicsDevice
#include <graphics/GraphicsDeviceFeature.h> // GraphicsDeviceFeatures
#include <vector> // std::vector
#include <dxgi.h> // IDXGIAdapter
#include <wrl/client.h> // ComPtr
#include <directx/d3d12.h> // D3D_FEATURE_LEVEL

namespace Earendil::D3D12GAL
{
	class DXGIOutputDevice;

	/**
	 * @brief Wrapper over a IDXGIAdapter1.
	 */
	class DXGIGraphicsDevice final : public Earendil::Graphics::IGraphicsDevice
	{
	public:
		explicit DXGIGraphicsDevice(Microsoft::WRL::ComPtr<IDXGIAdapter1> Adapter);

		// Inherited via IGraphicsDevice
		std::shared_ptr<Earendil::Graphics::IGraphicsOutputDevice> GetGraphicsOutputDeviceByIndex(std::size_t Index) const override;
		std::size_t GetGraphicsOutputDevicesCount() const override;
		Earendil::Graphics::GraphicsDeviceType GetDeviceType() const override;
		std::string GetDeviceDescription() const override;
		[[nodiscard]] const Earendil::Graphics::GraphicsDeviceFeatures& GetDeviceFeatures() const override;

		[[nodiscard]] Microsoft::WRL::ComPtr<IDXGIAdapter1> GetDXGIAdapter() const;
		[[nodiscard]] std::optional<D3D_FEATURE_LEVEL> GetHighestSupportedD3DFeatureLevel() const;
	private:
		/**
		 * @brief This should be called during initialization (the constructor), juste once.
		 * It performs a bunch of tests on the device to check compatibility with D3D12 and
		 * support for features.
		 */
		void InitializeDeviceFeatures();
		/**
		 * @brief This should be called during initialization (the constructor), just once.
		 * It sets the CachedDescription member variable to a string that represents this device's name.
		 */
		void InitializeDeviceDescription();
		/**
		 * @brief This should be called during initialization (the constructor) and everytime a WM_DISPLAYCHANGE message is received.
		 */
		void InitializeOutputDevices();

	private:
		Microsoft::WRL::ComPtr<IDXGIAdapter1> Adapter{ nullptr };
		std::vector<std::shared_ptr<DXGIOutputDevice>> OutputDevices;
		Earendil::Graphics::GraphicsDeviceType DeviceType{Earendil::Graphics::GraphicsDeviceType::UNKNOWN};
		std::string CachedDescription{};
		// Runtime detected features support
		Earendil::Graphics::GraphicsDeviceFeatures CachedDeviceFeatures{};
		std::optional<D3D_FEATURE_LEVEL> HighestSupportedD3D12FeatureLevel{};
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_DEVICE_H