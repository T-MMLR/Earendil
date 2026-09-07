#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_SERVICE_H
#define EARENDIL_PLUGINS_D3D12_GAL_SERVICE_H

#include <service/SelfRegisteringService.h> // SelfRegisteringService
#include <graphics/IGraphicsService.h>
#include <graphics/ResourceFormat.h> // ResourceFormatInfo, ResourceFormat
#include <vector> // std::vector
#include <memory> // std::shared_ptr
#include <utility> // std::variant
#include <mutex> // std::once_flag, std::call_once

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <wrl.h> // ComPtr
// Has to be installed either from https://github.com/microsoft/DirectX-Headers/blob/main/include/directx/, or using vcpkg (port : directx-headers)
#include <directx/d3dx12.h> // ID3D12DeviceFactory, ID3D12Device

#include "DXGI/DXGIVersion.h" // DXGI_MAX_VERSION, IDXGIFactory1, IDXGISwapChain

namespace Earendil::D3D12GAL
{
	class DXGIGraphicsDevice;
	class D3D12GraphicsLogicalDevice;

	class D3D12GALService final : public Earendil::Service::SelfRegisteringService<Earendil::Graphics::IGraphicsService>
	{
	public:
		D3D12GALService();
		~D3D12GALService() override;

		// Inherited via IGraphicsService
		[[nodiscard]] const std::string_view GetAPIName() const override;
		void Setup(bool WantsDebugEnabled) override;
		void Initialize() override;
		void Deinitialize() override;
		void BeforeRenderFrame() override;
		[[nodiscard]] std::shared_ptr<Earendil::Graphics::IGraphicsDevice> GetGraphicsDeviceByIndex(std::size_t Index) const override;
		[[nodiscard]] std::shared_ptr<Earendil::Graphics::IGraphicsDevice> GetSoftwareGraphicsDevice() const override;
		[[nodiscard]] std::size_t GetGraphicsDevicesCount() const override;
		[[nodiscard]] std::shared_ptr<Earendil::Graphics::IGraphicsDevice> GetUsedGraphicsDevice() const override;
		[[nodiscard]] std::shared_ptr<Earendil::Graphics::IGraphicsDevice> FindBestMatchingDevice(const Earendil::Graphics::GraphicsDeviceFilter& Filter) const override;
		std::weak_ptr<Earendil::Graphics::IGraphicsLogicalDevice> GetGraphicsLogicalDevice() const override;
		void SetPreferredGraphicsDevice(std::shared_ptr<Earendil::Graphics::IGraphicsDevice> GraphicsDevice) override;
		void SetPreferredGraphicsDevice(const Earendil::Graphics::GraphicsDeviceFilter& GraphicsDevice) override;
		void ResetPreferredGraphicsDevice() override;
		[[nodiscard]] Earendil::Graphics::ResourceFormatValueFlags GetBestSupportedSwapchainFormatValue() const override;
		[[nodiscard]] std::shared_ptr<Earendil::Graphics::ISwapChain> CreateSwapChain(const Earendil::Graphics::SwapChainCreationSettings& Settings) override;
		[[nodiscard]] bool IsDebugEnabled() const override;
		// TODO : test with DXGIAdapterRemovalSupportTest (https://github.com/microsoft/DirectX-Graphics-Samples/tree/master/Tools/DXGIAdapterRemovalSupportTest)
		[[nodiscard]] bool SupportsRuntimeDeviceRemoval() const override;
		[[nodiscard]] bool SupportsVariableRefreshRateTearingDisplay() const override;

		[[nodiscard]] Microsoft::WRL::ComPtr<ID3D12Device> GetD3D12LogicalDevice() const;
		[[nodiscard]] Microsoft::WRL::ComPtr<IDXGIFactory1> GetDXGIFactory() const;
		void LogLiveObjects();

		[[nodiscard]] static D3D12GALService* GetInstance();

	private:
		/**
		 * @brief Fills the support info for all needed resource formats.
		 */
		void InitializeResourceFormats();
		// Utility methods, the first one is not needed anymore
		D3D12_FEATURE_DATA_FORMAT_SUPPORT GetD3DFormatSupport(DXGI_FORMAT Format);

		// Application Initialization methods
		void InitializeAgilitySDK(); // Called once per application
		void InitializeDebugLayer(); // Called once per application

		// D3D State Initialization methods
		/**
		 * @brief This will be called several times, on device removed, or on preferred device change.
		 *
		 * Calls (in this order) :
		 * - DeinitializeD3DState
		 * - InitializeDXGIFactory
		 * - InitializeD3D12Device
		 */
		void InitializeD3DState();
		void InitializeDXGIFactory();
		/**
		 * Enumerates adapters using Factory.
		 * The software (WARP) adapter isn't created. It can be lazily initialized using GetSoftwareGraphicsDevice.
		 */
		void EnumerateAdapters();
		void InitializeD3D12Device();

		// Corresponding Application deinitialization methods
		void DeinitializeDebugLayer(); // Called once per application, only allowed if DebugEnabled is true
		void DeinitializeAgilitySDK(); // Called once per application

		/**
		 * @brief This will be called several times, on device removed, or on preferred device change.
		 *
		 * Calls (in this order) :
		 * - DeinitializeD3D12Device
		 * - DeinitializeD3D12Device
		 */
		void DeinitializeD3DState();
		void DeinitializeD3D12Device();
		// Reciprocal of InitializeDXGIFactory, but also deinitializes Adapters array, UsedAdapter and PreferredAdapter
		void DeinitializeDXGIFactory();

		void TestDREDSupport();
		// DRED-specific methods
		void EnableDRED(); // Called once per application
		// TODO : call this everytime an adapter is removed
		// See : https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12device-getdeviceremovedreason
		void LogDREDOutput();

		[[nodiscard]] std::shared_ptr<DXGIGraphicsDevice> GetPreferredGraphicsDeviceOrDefault() const;
		[[nodiscard]] std::vector<std::shared_ptr<DXGIGraphicsDevice>> GetGraphicsDevicesMatchingRequirements(const Earendil::Graphics::GraphicsDeviceFeatures& Requirements) const;

		// Call this on each frame, before render (in BeforeRenderFrame), and recreate DXGI factory if the return value is true
		// Source : https://github.com/microsoft/DirectX-Graphics-Samples/blob/master/Samples/Desktop/D3D12xGPU/src/D3D12xGPU.cpp
		bool QueryAdapterChanged();
		// Call this on each frame, before render (in BeforeRenderFrame), and recreate current adapter's output list if the return value is true
		bool QueryWindowOcclusionChanged();

	public:
		/**
		 * @brief The name of the underlying API implemented.
		 * Used in D3D12GALService::GetAPIName.
		 */
		static constexpr inline const char *const API_NAME{ "D3D12" };

	private:
		// In case we ever need to dynamically load D3D12 library, for now we statically link against it
		static inline const std::string D3D12_LIBRARY_NAME{ "D3D12.dll" };

		/**
		 * @brief Microsoft DirectX Agility SDK's DeviceFactory. Will be nullptr if Agility SDK could not be properly
		 * initialized. In that case, the D3D12 device will be created using the global D3D12CreateDevice.
		 */
		Microsoft::WRL::ComPtr<ID3D12DeviceFactory> DeviceFactory{ nullptr };

		/**
		 * @brief IDXGIFactory and IDXGIFactory1 usages shouldn't be mixed in the same application.
		 * Source : https://learn.microsoft.com/fr-fr/windows/win32/api/dxgi/nf-dxgi-createdxgifactory1
		 * IDXGIFactory1 support is assumed.
		 */
		Microsoft::WRL::ComPtr<IDXGIFactory1> Factory{ nullptr };
		/**
		 * @brief Whether the display supports tearing.
		 * It is required for variable refresh rate displays (VSync off).
		 * DXGI 1.5+.
		 */
		bool DXGISupportsTearing{ false };
		std::vector<std::shared_ptr<DXGIGraphicsDevice>> Adapters{};
		/**
		 * @brief mutable because of lazy initialization in const method GetSoftwareGraphicsDevice.
		 */
		mutable std::shared_ptr<DXGIGraphicsDevice> SoftwareAdapter{};

		/**
		 * @brief This is the application-specified preferred adapter to use when creating the D3D12 device.
		 * See D3D12GALService::SetPreferredGraphicsDevice overridden method. If it is not set (nullptr),
		 * the first hardware adapter (from the Adapters vector) will be chosen, or the WARP (software) adapter
		 * as a last resort.
		 * You can see this logic in D3D12GALService::GetPreferredGraphicsDeviceOrDefault.
		 */
		std::variant<std::shared_ptr<DXGIGraphicsDevice>, Earendil::Graphics::GraphicsDeviceFilter, std::monostate> PreferredAdapter{ std::monostate{} };
		Earendil::Graphics::GraphicsDeviceFilter AdapterFilter;

		/**
		 * @brief This is the adapter that was actually used and chosen to create the D3D12Device.
		 * If D3D12Device is valid, then this must be valid too.
		 */
		std::shared_ptr<DXGIGraphicsDevice> UsedAdapter{ nullptr };

		std::shared_ptr<D3D12GraphicsLogicalDevice> D3D12Device{ nullptr };

		// Set during Initialize, can be used to enable API validation and debug layers, and to enable certain API messages
		bool DebugEnabled{ false };
		// TODO : check using ID3D12Device::CheckFeatureSupport
		bool SupportsDRED{ false };

#if DXGI_MAX_VERSION >= 2
		// With DXGI 1.2, IDXGIFactory2 has a RegisterOcclusionStatusWindow method, which is used to detect window surface occlusion, minimization, maximization or output monitor connection/disconnection
		HANDLE WindowOcclusionEvent{ INVALID_HANDLE_VALUE };
		DWORD WindowOcclusionEventToken{ 0 };
#endif

		// With DXGI 1.6, IDXGIFactory7 has a RegisterAdaptersChangedEvent method, which is used in QueryAdapterChanged
#if DXGI_MAX_VERSION >= 6
		HANDLE AdaptersChangedEvent{ INVALID_HANDLE_VALUE };
		DWORD AdaptersChangedEventToken{ 0 };
#endif

		static D3D12GALService* Instance;
		static std::once_flag InstanceCreatedFlag;
};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_SERVICE_H

