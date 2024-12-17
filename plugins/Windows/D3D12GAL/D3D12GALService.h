#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_SERVICE_H
#define EARENDIL_PLUGINS_D3D12_GAL_SERVICE_H

#include <graphics/IGraphicsService.h>
#include <vector> // std::vector
#include <memory> // std::shared_ptr
#include <wrl.h> // ComPtr

// Has to be installed either from https://github.com/microsoft/DirectX-Headers/blob/main/include/directx/, or using vcpkg (port : directx-headers)
#include <directx/d3dx12.h> // ID3D12DeviceFactory, ID3D12Device

#include "DXGI/DXGIVersion.h" // DXGI_MAX_VERSION, IDXGIFactory1

namespace Earendil::D3D12GAL
{
	class DXGIGraphicsDevice;

	class D3D12GALService final : public Earendil::Graphics::IGraphicsService
	{
	public:
		[[nodiscard]] virtual const std::string_view GetAPIName() const override
		{
			return D3D12GALService::API_NAME;
		}

		// Inherited via IGraphicsService
		void Initialize(bool DebugEnabled) override;
		void Deinitialize() override;
		void BeforeRenderFrame() override;
		std::shared_ptr<Earendil::Graphics::IGraphicsDevice> GetGraphicsDeviceByIndex(std::size_t Index) const override;
		std::shared_ptr<Earendil::Graphics::IGraphicsDevice> GetSoftwareGraphicsDevice() const override;
		std::size_t GetGraphicsDevicesCount() const override;
		void SetPreferredGraphicsDevice(std::shared_ptr<Earendil::Graphics::IGraphicsDevice> GraphicsDevice) override;

		Earendil::App::WindowHandle GetWindow() const override;
		bool SetWindow(Earendil::App::WindowHandle Window) override;
		bool IsDebugEnabled() const override;
		// TODO : test with DXGIAdapterRemovalSupportTest (https://github.com/microsoft/DirectX-Graphics-Samples/tree/master/Tools/DXGIAdapterRemovalSupportTest)
		bool SupportsRuntimeDeviceRemoval() const override;


	private:
		void InitializeAgilitySDK();
		void InitializeDebugLayer();
		void InitializeDXGIFactory();
		void InitializeAdapters();
		void InitializeD3D12Device();
		void DeinitializeDebugLayer();
		void DeinitializeDXGIFactory();
		void DeinitializeAgilitySDK();
		void DeinitializeD3D12Device();
		void EnableDRED();
		[[nodiscard]] std::shared_ptr<Earendil::Graphics::IGraphicsDevice> GetPreferredGraphicsDeviceOrDefault() const;

		// Call this on each frame, before render, and recreate DXGI factory if the return value is true
		// Source : https://github.com/microsoft/DirectX-Graphics-Samples/blob/master/Samples/Desktop/D3D12xGPU/src/D3D12xGPU.cpp
		bool QueryAdapterChanged();

	public:
		static constexpr inline const char *const API_NAME{ "D3D12" };

	private:
		// In case we ever need to dynamically load D3D12 library, for now we statically link against it
		static inline const std::string D3D12_LIBRARY_NAME{ "D3D12.dll" };

		/**
		 * @brief Microsoft DirectX Agility SDK's DeviceFactory. Will be nullptr if Agility SDK could not be properly
		 * initialized. In that case, the D3D12 device will be created using the global D3D12CreateDevice.
		 */
		Microsoft::WRL::ComPtr<ID3D12DeviceFactory> DeviceFactory{ nullptr };
		// IDXGIFactory and IDXGIFactory1 usages shouldn't be mixed in the same application
		// Source : https://learn.microsoft.com/fr-fr/windows/win32/api/dxgi/nf-dxgi-createdxgifactory1
		Microsoft::WRL::ComPtr<IDXGIFactory1> Factory{ nullptr };
		std::vector<std::shared_ptr<DXGIGraphicsDevice>> Adapters{};
		std::shared_ptr<DXGIGraphicsDevice> PreferredAdapter{ nullptr };
		Microsoft::WRL::ComPtr<ID3D12Device> D3D12Device{ nullptr };

		// Set during Initialize, can be used to enable API validation and debug layers, and to enable certain API messages
		bool DebugEnabled{ false };
		// TODO : check using ID3D12Device::CheckFeatureSupport
		bool SupportsDRED{ false };

		// With DXGI 1.6, IDXGIFactory7 has a RegisterAdaptersChangedEvent method, which is used in QueryAdapterChanged
#if DXGI_MAX_VERSION >= 6
		HANDLE AdaptersChangedEvent{ INVALID_HANDLE_VALUE };
		DWORD AdaptersChangedEventToken{ 0 };
#endif
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_SERVICE_H

