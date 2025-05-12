#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_DEVICE_H
#define EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_DEVICE_H

#include <graphics/IGraphicsDevice.h> // IGraphicsDevice, Earendil::Graphics::DeviecLUID, Earendil::Graphics::INVALID_LUID
#include <graphics/GraphicsDeviceFeature.h> // GraphicsDeviceFeatures
#include <vector> // std::vector
#include <dxgi.h> // IDXGIAdapter
#include <wrl/client.h> // ComPtr
#include <directx/d3d12.h> // D3D_FEATURE_LEVEL

namespace Earendil::D3D12GAL
{
	class DXGIOutputDevice;

	static_assert(sizeof(Earendil::Graphics::DeviceLUID) == sizeof(::LUID), "D3D12 LUID size doesn't match Earendil's LUID type");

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
	 * @brief Wrapper over a IDXGIAdapter1.
	 */
	class DXGIGraphicsDevice final : public Earendil::Graphics::IGraphicsDevice
	{
	public:
		explicit DXGIGraphicsDevice(Microsoft::WRL::ComPtr<IDXGIAdapter1> Adapter);

		// Inherited via IGraphicsDevice
		[[nodiscard]] std::shared_ptr<Earendil::Graphics::IGraphicsOutputDevice> GetGraphicsOutputDeviceByIndex(std::size_t Index) const override;
		[[nodiscard]] std::size_t GetGraphicsOutputDevicesCount() const override;
		[[nodiscard]] Earendil::Graphics::GraphicsDeviceType GetDeviceType() const override;
		[[nodiscard]] std::string GetDeviceDescription() const override;
		[[nodiscard]] const Earendil::Graphics::GraphicsDeviceFeatures& GetDeviceFeatures() const override;
		[[nodiscard]] Earendil::Graphics::GraphicsDeviceVendor GetKnownVendor() const override;
		[[nodiscard]] Earendil::Graphics::DeviceLUID GetLUID() const override;

		[[nodiscard]] Microsoft::WRL::ComPtr<IDXGIAdapter1> GetDXGIAdapter() const;
		[[nodiscard]] std::optional<D3D_FEATURE_LEVEL> GetHighestSupportedD3DFeatureLevel() const;
	private:
		/**
		 * @brief This should be called during initialization (the constructor), just once.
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
		/**
		 * @brief This should be called during initialization (the constructor), just once.
		 * Initializes KnownVendorId and LUID.
		 */
		void InitializeVendor();

	private:
		/**
		 * The underlying IDXGIAdapter1 instance. Expected to be valid (not nullptr).
		 */
		Microsoft::WRL::ComPtr<IDXGIAdapter1> Adapter{ nullptr };
		std::vector<std::shared_ptr<DXGIOutputDevice>> OutputDevices;
		Earendil::Graphics::GraphicsDeviceType DeviceType{Earendil::Graphics::GraphicsDeviceType::UNKNOWN};
		std::string CachedDescription{};
		// Runtime detected features support
		Earendil::Graphics::GraphicsDeviceFeatures CachedDeviceFeatures{};
		std::optional<D3D_FEATURE_LEVEL> HighestSupportedD3D12FeatureLevel{};
		Earendil::Graphics::GraphicsDeviceVendor KnownVendorId{ Earendil::Graphics::GraphicsDeviceVendor::UNKNOWN };
		Earendil::Graphics::DeviceLUID LUID{ Earendil::Graphics::INVALID_LUID };
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_DXGI_GRAPHICS_DEVICE_H