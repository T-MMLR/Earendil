#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_DEVICE_H
#define EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_DEVICE_H

#include <graphics/IGraphicsDevice.h> // IGraphicsDevice
#include <vector> // std::vector
#include <dxgi.h> // IDXGIAdapter
#include <wrl/client.h> // ComPtr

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

		Microsoft::WRL::ComPtr<IDXGIAdapter1> GetDXGIAdapter() const;
	private:
		void InitializeDeviceDescription();
		/**
		 * @brief This should be called during initialization and everytime a WM_DISPLAYCHANGE message is received.
		 */
		void InitializeOutputDevices();

	private:
		Microsoft::WRL::ComPtr<IDXGIAdapter1> Adapter{ nullptr };
		std::vector<std::shared_ptr<DXGIOutputDevice>> OutputDevices;
		Earendil::Graphics::GraphicsDeviceType DeviceType{Earendil::Graphics::GraphicsDeviceType::UNKNOWN};
		std::string CachedDescription{};
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_DEVICE_H