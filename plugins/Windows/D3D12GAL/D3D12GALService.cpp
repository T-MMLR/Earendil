#include "D3D12GALService.h"

#include "D3D12GAL.h" // D3D12GAL_LOGGER
#include "D3D12GraphicsLogicalDevice.h" // D3D12GraphicsLogicalDevice
#include "DXGI/DXGIGraphicsDevice.h" // DXGIGraphicsDevice
#include "DXGI/DXGIUtils.h" // SwapChainCreationSettingsToDXGI
#include "DXGI/DXGIOutputDevice.h" // DXGIOutputDevice
#include <common/Logger.h> // LOG_DEBUG, LOG_INFO, LOG_ERROR_BREAK, LOG_WARN
#include <common/Asserts.h> // ASSERT_CALLED_ONCE, ASSERT_N_EQUAL, ASSERT_EQUAL
#include <common/Utils_Windows.h> // GetLastErrorCodeString
#include <d3d12sdklayers.h> // ID3D12Debug, ID3D12Debug1
#include <dxgidebug.h> // IDXGIInfoQueue

using namespace Microsoft::WRL;

// Static variable
Earendil::D3D12GAL::D3D12GALService *Earendil::D3D12GAL::D3D12GALService::Instance{ nullptr };

Earendil::D3D12GAL::D3D12GALService::D3D12GALService()
{
	ASSERT_EQUAL(Instance, nullptr);
	Instance = this;
}

Earendil::D3D12GAL::D3D12GALService::~D3D12GALService()
{
	Instance = nullptr;
}

const std::string_view Earendil::D3D12GAL::D3D12GALService::GetAPIName() const
{
	return D3D12GALService::API_NAME;
}

void Earendil::D3D12GAL::D3D12GALService::Setup(bool DebugEnabled)
{
	ASSERT_CALLED_ONCE();
	this->DebugEnabled = DebugEnabled;

	LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "Setting up D3D12 service. Debug enabled : {}.", this->DebugEnabled);

	// --- Agility SDK and debug feature initialization

	// These should only be called once per application
	InitializeAgilitySDK();

	// DXGI 1.6 added DXGIDeclareAdapterRemovalSupport();
	// It doesn't matter which graphics API you use later (Vulkan, D3D), since it's at DXGI level.
	// That's why the call was moved to Application_Windows.cpp.

	// --- Debug features setup

#if EARENDIL_DEBUG
	if (this->DebugEnabled)
	{
		InitializeDebugLayer();

		// Initializes this->SupportsDRED
		TestDREDSupport();
		if (this->SupportsDRED)
		{
			EnableDRED();
		}
	}
#endif

	// This is almost the same as InitializeD3DState, except we don't create the D3D device

	DeinitializeD3DState();
	InitializeDXGIFactory();
	// And enumerates adapters

	LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "D3D12 service set up ({} graphics devices found).", GetGraphicsDevicesCount());
}

void Earendil::D3D12GAL::D3D12GALService::Initialize()
{
	ASSERT_CALLED_ONCE();
	LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "Initializing D3D12 service. Debug enabled : {}.", this->DebugEnabled);

	// --- Full D3D state initialization

	// After a call to setup, there is no need to call the full InitializeD3DState (does a lot of redundant work)
	if (DeviceFactory && Factory)
	{
		InitializeD3D12Device();
	}
	else
	{
		LOG_WARN(::D3D12GAL::D3D12GAL_LOGGER, "Full D3D state initialization required (device factory and DXGI factory are bothg invalid). Was Setup called ?");
		// Initialize all devices, and create D3D12 logical devices
		InitializeD3DState();
	}

	LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "D3D12 service initialized.");
}

void Earendil::D3D12GAL::D3D12GALService::Deinitialize()
{
	LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "Deinitializing D3D12 service. Debug enabled : {}.", this->DebugEnabled);

	// Deinitialization is performed in reverse order
	DeinitializeD3DState();
	DeinitializeDebugLayer(); // Called once per application
	DeinitializeAgilitySDK(); // Called once per application

	ResetAllFormatSupports();

	ASSERT_EQUAL(DeviceFactory, nullptr);
	ASSERT_EQUAL(Factory, nullptr);
	ASSERT_EQUAL(PreferredAdapter.index(), 2);
	ASSERT_EQUAL(UsedAdapter, nullptr);
	ASSERT_EQUAL(D3D12Device, nullptr);
	ASSERT(Adapters.empty());
#if DXGI_MAX_VERSION >= 6
	ASSERT_EQUAL(AdaptersChangedEvent, INVALID_HANDLE_VALUE);
	ASSERT_EQUAL(AdaptersChangedEventToken, 0);
#endif
}

std::shared_ptr<Earendil::Graphics::IGraphicsDevice> Earendil::D3D12GAL::D3D12GALService::GetGraphicsDeviceByIndex(std::size_t Index) const
{
	if (Index >= GetGraphicsDevicesCount())
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Called GetGraphicsDeviceByIndex with invalid index '{}' (graphics device count : '{}').", Index, GetGraphicsDevicesCount());
		return nullptr;
	}
	return Adapters[Index];
}

std::shared_ptr<Earendil::Graphics::IGraphicsDevice> Earendil::D3D12GAL::D3D12GALService::GetSoftwareGraphicsDevice() const
{
	LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Not implemented.");
	// TODO : lazily create WARP device (if (SoftwareDevice == nullptr) Adapter->EnumWARPAdapter(...)) or Factory->CreateSoftwareAdapter
	return std::shared_ptr<Earendil::Graphics::IGraphicsDevice>();
}

std::size_t Earendil::D3D12GAL::D3D12GALService::GetGraphicsDevicesCount() const
{
	return Adapters.size();
}

std::shared_ptr<Earendil::Graphics::IGraphicsDevice> Earendil::D3D12GAL::D3D12GALService::FindBestMatchingDevice(const Earendil::Graphics::GraphicsDeviceFilter& Filter) const
{
	// If a device LUID is provided, the function must return a matching device or nullptr
	if (Filter.LUID.has_value())
	{
		const Earendil::Graphics::DeviceLUID& searched_LUID{ Filter.LUID.value() };
		for (std::size_t i{ 0 }; i < GetGraphicsDevicesCount(); ++i)
		{
			std::shared_ptr<Earendil::Graphics::IGraphicsDevice> device{ GetGraphicsDeviceByIndex(i) };
			ASSERT_N_EQUAL(device, nullptr);
			if (device->GetLUID() == searched_LUID)
			{
				return device;
			}

		}
		return nullptr;
	}

	if (Filter.DeviceIndex.has_value())
	{
		const std::size_t device_index{ Filter.DeviceIndex.value() };
		if (device_index < GetGraphicsDevicesCount())
		{
			return GetGraphicsDeviceByIndex(device_index);
		}
		else
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Requested graphics device index {} out of bounds ({} devices).", device_index, GetGraphicsDevicesCount());
			return nullptr;
		}
		return nullptr;
	}

	if (Filter.Description.has_value())
	{
		for (std::size_t i{ 0 }; i < GetGraphicsDevicesCount(); ++i)
		{
			const std::string& searched_description{ Filter.Description.value() };
			std::shared_ptr<Earendil::Graphics::IGraphicsDevice> device{ GetGraphicsDeviceByIndex(i) };
			ASSERT_N_EQUAL(device, nullptr);
			if (device->GetDeviceDescription() == searched_description)
			{
				return device;
			}
		}
		return nullptr;
	}

	if (Filter.Vendor)
	{
		for (std::size_t i{ 0 }; i < GetGraphicsDevicesCount(); ++i)
		{
			const Earendil::Graphics::GraphicsDeviceVendor searched_vendor{ Filter.Vendor.value() };
			std::shared_ptr<Earendil::Graphics::IGraphicsDevice> device{ GetGraphicsDeviceByIndex(i) };
			ASSERT_N_EQUAL(device, nullptr);
			if (device->GetKnownVendor() == searched_vendor)
			{
				return device;
			}
		}
		return nullptr;
	}

	// If a device type (hardware or software) is set
	if (Filter.DeviceType != Earendil::Graphics::GraphicsDeviceType::UNKNOWN)
	{
		for (std::size_t i{ 0 }; i < GetGraphicsDevicesCount(); ++i)
		{
			std::shared_ptr<Earendil::Graphics::IGraphicsDevice> device{ GetGraphicsDeviceByIndex(i) };
			ASSERT_N_EQUAL(device, nullptr);
			if (device->GetDeviceType() == Filter.DeviceType)
			{
				return device;
			}
		}
	}

	// In the future, allow to search for other criteria without the constraint of strict matching

	// If none found, return the first one or nullptr if no devices found
	if (GetGraphicsDevicesCount() > 0)
	{
		return GetGraphicsDeviceByIndex(0);
	}
	else
	{
		return nullptr;
	}
}

std::weak_ptr<Earendil::Graphics::IGraphicsLogicalDevice> Earendil::D3D12GAL::D3D12GALService::GetGraphicsLogicalDevice() const
{
	return D3D12Device;
}


void Earendil::D3D12GAL::D3D12GALService::SetPreferredGraphicsDevice(std::shared_ptr<Earendil::Graphics::IGraphicsDevice> GraphicsDevice)
{
	// Reset of the preferred graphics is requested
	if (GraphicsDevice == nullptr)
	{
		ResetPreferredGraphicsDevice();
		return;
	}

	// Only test this in debug
#if defined(EARENDIL_DEBUG)
	if (auto it = std::find(Adapters.begin(), Adapters.end(), GraphicsDevice); it == Adapters.end())
	{
		PreferredAdapter = std::monostate{};
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "The provided graphics device isn't part of the known graphics devices list : '{}'.", GraphicsDevice->GetDeviceDescription());
		return;
	}
#endif

	PreferredAdapter = std::dynamic_pointer_cast<DXGIGraphicsDevice>(GraphicsDevice);
	
	// Detect incorrect class passed to this method
	ASSERT(std::holds_alternative<std::shared_ptr<DXGIGraphicsDevice>>(PreferredAdapter));

	// Force D3D12 state re-creation
	InitializeD3DState();
}

void Earendil::D3D12GAL::D3D12GALService::SetPreferredGraphicsDevice(const Earendil::Graphics::GraphicsDeviceFilter& GraphicsDevice)
{
	PreferredAdapter = GraphicsDevice;
}

void Earendil::D3D12GAL::D3D12GALService::ResetPreferredGraphicsDevice()
{
	PreferredAdapter = std::monostate{};
}

Earendil::App::WindowHandle Earendil::D3D12GAL::D3D12GALService::GetWindow() const
{
	if (Factory)
	{
		HWND window_handle{ nullptr };
		if (FAILED(Factory->GetWindowAssociation(&window_handle)))
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get window handle associated with DXGI factory : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return nullptr;
		}
		return window_handle;
	}
	return nullptr;
}

bool Earendil::D3D12GAL::D3D12GALService::SetWindow(Earendil::App::WindowHandle Window)
{
	if (!Factory)
	{
		return false;
	}

	// MakeWindowAssociation allows DXGI to monitor the window's messages, and to stop monitoring the previous window's messages.
	// Using the "Flags" parameter, we can configure if we want to exclude certain events from being received :
	// - DXGI_MWA_NO_WINDOW_CHANGES : DXGI won't be aware of mode changes
	// - DXGI_MWA_NO_ALT_ENTER : DXGI won't respond to a ALT+ENTER sequence
	// - DXGI_MWA_NO_PRINT_SCREEN : DXGI won't respond to PRINT SCREEN key
	// This is useful for applications that don't want the default DXGI behavior when going into fullscreen, and prefer to handle it themselves.

	// TODO : also update swap chain
	if (Window)
	{
		if (FAILED(Factory->MakeWindowAssociation(static_cast<HWND>(Window), 0)))
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get associate DXGI factory with window : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return false;
		}
		return true;
	}
	else
	{
		// If the window handle is nullptr, then the "Flags" parameter has to be 0.
		if (FAILED(Factory->MakeWindowAssociation(nullptr, 0)))
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not reset DXGI factory window association (0 handle value) : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return false;
		}
		return true;
	}
	return false;
}

std::shared_ptr<Earendil::Graphics::ISwapChain> Earendil::D3D12GAL::D3D12GALService::CreateSwapChain(const Earendil::Graphics::SwapChainCreationSettings& Settings)
{
	using Earendil::Graphics::SwapChainCreationFlags;

	ASSERT_N_EQUAL(Factory, nullptr);
	ASSERT_N_EQUAL(D3D12Device, nullptr);
	ASSERT_N_EQUAL(UsedAdapter, nullptr);
	
	const Earendil::Graphics::ResourceFormatInfo& format_info{ GetFormatInfo(Settings.BufferSettings.Format) };
	ASSERT(format_info.IsSupported());
	ASSERT(format_info.GetSupportInfo().value().SupportedUsages & Earendil::Graphics::ResourceFormatUsageFlags::DISPLAYABLE);

	Earendil::Graphics::SwapChainCreationSettings settings_copy{ Settings };

#if DXGI_MAX_VERSION >= 2
	Microsoft::WRL::ComPtr<IDXGIFactory2> factory_2{ nullptr };
	Microsoft::WRL::ComPtr<IDXGISwapChain1> swap_chain1{ nullptr };

	// If tearing/VRR is requested but not supported
	if (settings_copy.CreationFlags & static_cast<std::underlying_type_t<SwapChainCreationFlags>>(SwapChainCreationFlags::ALLOW_TEARING_IF_SUPPORTED))
	{
		if (!DXGISupportsTearing)
		{
			LOG_ERROR(::D3D12GAL::D3D12GAL_LOGGER, "Requested tearing for swap chain creation but tearing is not supported on this graphics device : '{}'.", UsedAdapter->GetDeviceDescription());
		}

		settings_copy.CreationFlags &= ~static_cast<std::underlying_type_t<SwapChainCreationFlags>>(SwapChainCreationFlags::ALLOW_TEARING_IF_SUPPORTED);
	}

	// Support for MPO/Overlay
	if (settings_copy.CreationFlags & static_cast<std::underlying_type_t<SwapChainCreationFlags>>(SwapChainCreationFlags::OVERLAY))
	{
		const Earendil::Graphics::IGraphicsDevice& logical_device{ D3D12Device->GetUnderlyingGraphicsDevice() };
		bool all_support_overlay{ false };
		for (std::size_t output_index{ 0 }; output_index < logical_device.GetGraphicsOutputDevicesCount(); ++output_index)
		{
			std::shared_ptr<Earendil::D3D12GAL::DXGIOutputDevice> dxgi_output{ std::dynamic_pointer_cast<Earendil::D3D12GAL::DXGIOutputDevice>(logical_device.GetGraphicsOutputDeviceByIndex(output_index)) };
			ASSERT_N_EQUAL(dxgi_output, nullptr);

			
			if (!dxgi_output->SupportsHardwareMultiplaneOverlayComposition())
			{
				all_support_overlay = false;
				break;
			}
			else if (!all_support_overlay)
			{
				all_support_overlay = true;
			}
		}

		if (all_support_overlay)
		{
			// TODO : create swap chain with CreateSwapChainForCoreWindow
		}
	}

	if (SUCCEEDED(Factory->QueryInterface(IID_PPV_ARGS(factory_2.GetAddressOf()))))
	{
		DXGI_SWAP_CHAIN_DESC1 desc1{ Earendil::D3D12GAL::SwapChainCreationSettingsToDXGI1(settings_copy) };
		DXGI_SWAP_CHAIN_FULLSCREEN_DESC fullscreen_desc{ Earendil::D3D12GAL::SwapChainCreationSettingsToDXGI_SWAP_CHAIN_FULLSCREEN_DESC(settings_copy) };

		std::shared_ptr<DXGIOutputDevice> restricted_output{ std::dynamic_pointer_cast<DXGIOutputDevice>(settings_copy.RestrictedOutput.lock()) };
		// D3D11 and previous would take the ID3D12Device as the 1st parameter. For D3D12, it is the direct command queue.
		if (FAILED(factory_2->CreateSwapChainForHwnd(D3D12Device->GetDirectQueue().GetD3D12CommandQueue().Get(), static_cast<HWND>(GetWindow()), &desc1, &fullscreen_desc, restricted_output ? restricted_output->GetDXGIOutput().Get() : nullptr, swap_chain1.GetAddressOf())))
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not create DXGI2.0 swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return nullptr;
		}
	
		if (settings_copy.CreationFlags & static_cast<std::underlying_type_t<SwapChainCreationFlags>>(SwapChainCreationFlags::WAIT_FOR_PRESENT))
		{
			// TODO : IDXGISwapChain2::SetMaximumFrameLatency and IDXGISwapChain2::GetFrameLatencyWaitableObject
		}
	}
#endif
	// Fallback method :

	// Since D3D 11.3 DXGIFactory::CreateSwapChain is not recommended anymore
	Microsoft::WRL::ComPtr<IDXGISwapChain> swap_chain{ nullptr };
	DXGI_SWAP_CHAIN_DESC desc{ Earendil::D3D12GAL::SwapChainCreationSettingsToDXGI(settings_copy, GetWindow()) };

	// D3D11 and previous would take the ID3D12Device as the 1st parameter. For D3D12, it is the direct command queue.
	if (FAILED(Factory->CreateSwapChain(D3D12Device->GetDirectQueue().GetD3D12CommandQueue().Get(), &desc, swap_chain.GetAddressOf())))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not create DXGI1.0 swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return nullptr;
	}

	if (!settings_copy.RestrictedOutput.expired())
	{
		LOG_WARN(::D3D12GAL::D3D12GAL_LOGGER, "Fallback to D3D11.1 CreateSwapChain. The provided output ({}) to restrict content to could not be used.", Settings.RestrictedOutput.lock()->GetName());
	}


	return nullptr; // TODO : create DXGI swap chain wrapper
}

bool Earendil::D3D12GAL::D3D12GALService::IsDebugEnabled() const
{
	return DebugEnabled;
}



void Earendil::D3D12GAL::D3D12GALService::InitializeAgilitySDK()
{
	ASSERT_CALLED_ONCE();
	ASSERT_EQUAL(DeviceFactory, nullptr);
	if (DeviceFactory)
	{
		LOG_DEBUG(::D3D12GAL::D3D12GAL_LOGGER, "Initializing DirectX Agility SDK. Previous device factory found, destroying it.");
		DeinitializeAgilitySDK();
	}

	ASSERT_EQUAL(DeviceFactory, nullptr);

	LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "Initializing DirectX Agility SDK (version {}).", D3D12_SDK_VERSION);
	
	// See documentation : https://github.com/microsoft/DirectX-Specs/blob/master/d3d/D3D12Redistributable.md

	// Each app can now distribute their own version of D3D12Core.dll with the app files. This way, the program can have a newer, more
	// up to date D3D than what is installed on the host system.
	// D3D12.dll is just a light loader, installed on the OS, which tries to load the most recent D3D12Core.dll (either from the program's files or the OS
	// installed DirectX files, depending on which is more up to date).
	// To export to the D3D runtime which version we're using, we need to export those symbols FROM THE MAIN EXECUTABLE MODULE, NOT THIS DLL :
	// extern "C" { _declspec(dllexport) extern const UINT D3D12SDKVersion = D3D12_SDK_VERSION; }
	// extern "C" { _declspec(dllexport) extern const char *D3D12SDKPath = u8".\\D3D12\\"; }
	// ^ UTF-8 string path specifying which directory, within the application files, relative to the main executable, contains D3D12Core.dll, D3D12SDKLayers.dll...
	
	// Instead of defining the version using a magic constant, use D3D12_SDK_VERSION, provided in "directx/d3d12.h"

	// This is unfortunate, but we'll have define and export in the main Windows entry point definition file.
	
	


	// Instead of statically linking agains D3D12.dll, we can also load it dynamically, and get the symbol "D3D12GetInterface"
	// and store it using the function pointer type PFN_D3D12_GET_INTERFACE defined in "directx/d3d12.h"
	// This is what godot does. It avoids having to statically link against D3D12, which will crash if the DLL is not found in the host
	// system. Here, since we have our own separate module, this is fine.
	
	// We need to get a specific D3D12 interface, defined by their class GUID.
	// The following CLSIDs are defined :

	// DEFINE_GUID(CLSID_D3D12Debug, 0xf2352aeb, 0xdd84, 0x49fe, 0xb9, 0x7b, 0xa9, 0xdc, 0xfd, 0xcc, 0x1b, 0x4f);
	// DEFINE_GUID(CLSID_D3D12Tools, 0xe38216b1, 0x3c8c, 0x4833, 0xaa, 0x09, 0x0a, 0x06, 0xb6, 0x5d, 0x96, 0xc8);
	// DEFINE_GUID(CLSID_D3D12DeviceRemovedExtendedData, 0x4a75bbc4, 0x9ff4, 0x4ad8, 0x9f, 0x18, 0xab, 0xae, 0x84, 0xdc, 0x5f, 0xf2);
	// DEFINE_GUID(CLSID_D3D12SDKConfiguration, 0x7cda6aca, 0xa03e, 0x49c8, 0x94, 0x58, 0x03, 0x34, 0xd2, 0x0e, 0x07, 0xce);
	// They correspond, respectively, to the following interfaces :

	// ID3D12Debug interface
	// ID3D12Tools interface
	// ID3D12DeviceRemovedExtendedDataSettings interface
	// ID3D12SDKConfiguration interface
	// Here we only care about the last one.

	// The other interfaces can be queried using D3D12GetInterface, or, after creating a ID3D12DeviceFactory using its method GetConfigurationInterface.
	// This ties the queried interface to the device factory, making any debug interface change only visible to this factory.
	// Using ID3D12DeviceFactory::ApplyToGlobalState, it doesn't matter if we use interfaces obtained from GetConfigurationInterface or the free-standing
	// D3D12GetInterface, settings will be applied globally to all device factories and devices.

	ComPtr<ID3D12SDKConfiguration> sdk_config{ nullptr };
	if (FAILED(D3D12GetInterface(CLSID_D3D12SDKConfiguration, IID_PPV_ARGS(sdk_config.GetAddressOf()))))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get ID3D12SDKConfiguration interface : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}
	// ID3D12SDKConfiguration by itself is useless. It only defines one method : SetSDKVersion.
	// This method is only available in Windows Developer Mode, and can be called before device creation (otherwise the device gets removed)
	// to override the D3D12Core.dll path. If the OS version is more recent, this doesn't have an effect, the OS version will be used.
	// This is for development purposes only.


	ComPtr<ID3D12SDKConfiguration1> sdk_config_1{ nullptr };
	if (FAILED(sdk_config->QueryInterface(sdk_config_1.GetAddressOf())))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get ID3D12SDKConfiguration1 from ID3D12SDKConfiguration : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}

	// You have to pass in the desired SDK version and provide a redistribuable search path, relative to the main executable.
	// These should be the same as the ones exported in the main application !
	if (FAILED(sdk_config_1->CreateDeviceFactory(D3D12_SDK_VERSION, ".\\D3D12\\", IID_PPV_ARGS(DeviceFactory.GetAddressOf()))))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not create ID3D12DeviceFactory using DirectX Agility SDK (version {}) : '{}'.", D3D12_SDK_VERSION, Earendil::Windows::GetLastErrorCodeString());
		return;
	}

	ASSERT_N_EQUAL(DeviceFactory, nullptr);


	// Make all current and future debug interface changes visible to other device factories, by storing them in the global state.
	if (FAILED(DeviceFactory->ApplyToGlobalState()))
	{
		DeinitializeAgilitySDK();
		return;
	}

	// Call DeviceFactory->GetConfigurationInterface() here if needed

	// A device factory is always created with the default settings, even after ApplyToGlobalState is called.
	// We have to manually initialize from the global state.
	// If the redist SDK version doesn't support it, this call retuns D3D12_ERROR_INVALID_REDIST.
	HRESULT hr = DeviceFactory->InitializeFromGlobalState();

	if (hr == D3D12_ERROR_INVALID_REDIST)
	{
		// TODO : log specific error but we might want to continue execution and instead apply all settings with debug interfaces manually
		LOG_ERROR(::D3D12GAL::D3D12GAL_LOGGER, "The Agility SDK redist version ({}) doesn't support InitializeFromGlobalState. Skipping it...", D3D12_SDK_VERSION);
	}
	// Other error
	else if (FAILED(hr))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not initialize ID3D12DeviceFactory (DirectX Agility SDK) from global state : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		DeinitializeAgilitySDK();
		return;
	}

	// Here, before device creation, we can set flags, of enum type D3D12_DEVICE_FACTORY_FLAGS.
	// It doesn't affect already created devices.
	// DeviceFactory->SetFlags()
	// This is mostly to handle what to do if another device has already been created and the driver doesn't support independant devices
	// (only singletons like in the old D3D12CreateDevice API).

	// Now we're ready to create the D3D12 device


	// See : https://github.com/EpicGames/UnrealEngine/blob/1308e62273a620dd4584b830f6b32cd8200c2ad3/Engine/Source/Runtime/D3D12RHI/Private/D3D12Adapter.cpp#L408
	// See : https://github.com/godotengine/godot/blob/bbc54692c05ff6a85a6aeefbf5b9c87de91983d8/drivers/d3d12/rendering_context_driver_d3d12.cpp#L104
	// See : https://github.com/andrejnau/FlyCube/blob/c05555f8f2b7a6fbc2bb07587a6adbf19653505c/src/FlyCube/Instance/DXInstance.cpp#L29
}

void Earendil::D3D12GAL::D3D12GALService::InitializeDebugLayer()
{
	ASSERT_CALLED_ONCE();
	if (DebugEnabled)
	{
		LOG_DEBUG(::D3D12GAL::D3D12GAL_LOGGER, "Debug is enabled. Initializing D3D12 debug layer.");
		ComPtr<ID3D12Debug> debug_controller{ nullptr };
		if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(debug_controller.GetAddressOf()))))
		{
			// It must be called before the D3D12 device is created, otherwise the D3D12 device will be removed
			debug_controller->EnableDebugLayer();

			ComPtr<ID3D12Debug1> debug_controller_1{ nullptr };
			if (debug_controller && SUCCEEDED(debug_controller->QueryInterface(IID_PPV_ARGS(debug_controller_1.GetAddressOf()))))
			{
				// Documentation : https://learn.microsoft.com/en-us/windows/win32/direct3d12/using-d3d12-debug-layer-gpu-based-validation
				debug_controller_1->SetEnableGPUBasedValidation(true);
			}
			else
			{
				LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get 'ID3D12Debug1' Debug Interface (from 'ID3D12Debug') : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			}
		}
		else
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get 'ID3D12Debug' Debug Interface : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}

#if DXGI_MAX_VERSION >= 3
		// DXGIGetDebugInterface1 comes from dxgi1_3.h.
		// DXGIGetDebugInterface comes from the dxgidebug dll (and dxgidebug.h header), which you need to access using LoadPackagedLibrary and GetModuleHandle.
		// Since this is not allowed for windows store apps, DXGIGetDebugInterface1 was added for DXGI.
		ComPtr<IDXGIInfoQueue> dxgi_info_queue{ nullptr };

		// Can be used to get any of the following interfaces : IDXGIDebug, IDXGIDebug1, and IDXGIInfoQueue
		// The first parameter ("Flags") is unused.
		if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(dxgi_info_queue.GetAddressOf()))))
		{
			// Break on corruption and errors, but not warnings, info or messages
			dxgi_info_queue->SetBreakOnSeverity(DXGI_DEBUG_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_ERROR, true);
			dxgi_info_queue->SetBreakOnSeverity(DXGI_DEBUG_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_CORRUPTION, true);
		}
		else
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get D3D12 Debug Info Queue Interface : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
#endif
	}
}

void Earendil::D3D12GAL::D3D12GALService::InitializeD3DState()
{
	LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "Re-creating D3D12 state.");

	// First, as this method might be called several times at runtime, deinitialize the D3D state :
	// - DXGI Factory
	// - Adapters
	// - D3D12Device
	DeinitializeD3DState();

	// --- DXGI factory initialization, from agility SDK if correctly initialized, if possible
	InitializeDXGIFactory();
	// And enumerates adapters

	// Main logic should follow : https://github.com/microsoft/DirectX-Graphics-Samples/blob/master/Samples/Desktop/D3D12xGPU/src/D3D12xGPU.cpp

	// Before working with D3D API and creating the D3D device, we can enable experimental features
	// D3D12EnableExperimentalFeatures

	// Maybe expose a command-line argument to select the preferred adapter by index (or by name), instead of automatically choosing
	// Also allow to select the WARP device
	// Also allow to select GPU preference enum value

	// Unreal Engine builds a list of matching adapters, then select the first one by default

	// --- D3D initialization

	InitializeD3D12Device();
	// See : https://github.com/godotengine/godot/blob/bbc54692c05ff6a85a6aeefbf5b9c87de91983d8/drivers/d3d12/rendering_device_driver_d3d12.cpp#L6299

}

void Earendil::D3D12GAL::D3D12GALService::InitializeDXGIFactory()
{
	ASSERT_EQUAL(Factory, nullptr);

	// TODO : this is not needed anymore, as it is already done in the calling code
	// Factory can be non-nullptr, it will be freed
	//if (Factory)
	//{
	//	LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "DXGI Factory already exists. Deinitializing it before re-initialization.");
	//	DeinitializeDXGIFactory();
	//}

#if DXGI_MAX_VERSION >= 3
	IDXGIFactory2 *factory{ nullptr };
	// If DXGI 1.3+, use CreateDXGIFactory2

	// As of now, the only flags available are
	// - 0 : no flag set
	// - DXGI_CREATE_FACTORY_DEBUG (0x01) : enable debug
	// Source : https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_3/nf-dxgi1_3-createdxgifactory2
	// The debug flag is automatically set if a factory is implicitly created or by a call to D3D12CreateDevice with D3D12_CREATE_DEVICE_DEBUG
	const UINT DXGI_FACTORY_CREATE_FLAGS{DebugEnabled ? DXGI_CREATE_FACTORY_DEBUG : 0u};


	HRESULT hr = CreateDXGIFactory2(DXGI_FACTORY_CREATE_FLAGS, IID_PPV_ARGS(&factory));

#elif DXGI_FACTORY_MAX_VERSION >= 1
	IDXGIFactory1 *factory{ nullptr };
	// If DXGI 1.1+, use CreateDXGIFactory1
	// CreateDXGIFactory is only for DXGI1.0, and IDXGIFactory
	// For any IDXGIFactoryX, at least CreateDXGIFactory1 has to be used
	// Since CreateDXGIFactory1 and CreateDXGIFactory are both part of dxgi.h (DXGI 1.0 and 1.1), always use CreateDXGIFactory1
	HRESULT hr = CreateDXGIFactory1(IID_PPV_ARGS(&factory));
	// CreateDXGIFactory1 and CreateDXGIFactory have the same function prototype
#endif 

	if (SUCCEEDED(hr))
	{
		Factory = factory;

#if DXGI_MAX_VERSION >= 6
		ComPtr<IDXGIFactory7> factory_7 { nullptr };
		if (SUCCEEDED(Factory->QueryInterface(IID_PPV_ARGS(factory_7.GetAddressOf()))))
		{
			ASSERT_EQUAL(AdaptersChangedEvent, INVALID_HANDLE_VALUE);
			// CreateEvent returns NULL on failure
			AdaptersChangedEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
			if (AdaptersChangedEvent == NULL)
			{
				LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not create win32 Event for 'AdaptersChangedEvent' : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			}
			else
			{
				if (FAILED(factory_7->RegisterAdaptersChangedEvent(AdaptersChangedEvent, &AdaptersChangedEventToken)))
				{
					LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not register 'AdaptersChangedEvent' on IDXGIFactory7 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
				}
			}
		}
#endif

#if DXGI_MAX_VERSION >= 5
		ComPtr<IDXGIFactory5> factory_5{ nullptr };
		if (SUCCEEDED(Factory->QueryInterface(IID_PPV_ARGS(factory_5.GetAddressOf()))))
		{
			if (FAILED(factory_5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &DXGISupportsTearing, sizeof(DXGISupportsTearing))))
			{
				// Do not log failure here, this happens normally
				DXGISupportsTearing = false;
			}
		}
		else
		{
			DXGISupportsTearing = false;
		}
#else
		DXGISupportsTearing = false;
#endif

		LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "Display tearing is supported : {}.", DXGISupportsTearing);

		EnumerateAdapters();
	}
	else
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not create DXGI Factory : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}
}

void Earendil::D3D12GAL::D3D12GALService::EnumerateAdapters()
{
	// There is no difference in functionality between EnumAdapters and EnumAdapters1.
	// It is preferred to used EnumAdapters1, since most of the code is working with DXGI1.1+ interfaces.
	// By convention, adapter with index 0 is always the one with the output on which the desktop primary is displayed

	ASSERT_N_EQUAL(Factory, nullptr);
	ASSERT_EQUAL(Adapters.size(), 0);

	ComPtr<IDXGIAdapter1> adapter{ nullptr };
#if DXGI_MAX_VERSION >= 6
	ComPtr<IDXGIFactory6> factory_6{ nullptr };
	if (SUCCEEDED(Factory->QueryInterface(IID_PPV_ARGS(factory_6.GetAddressOf()))))
	{
		// Using the DXGI_GPU_PREFERENCE we can sort the results by preference. This doesn't filter out results.
		// Here, external and dedicated GPUs will appear first.
		for (UINT adapter_index{ 0u }; factory_6->EnumAdapterByGpuPreference(adapter_index, DXGI_GPU_PREFERENCE::DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(adapter.GetAddressOf())) != DXGI_ERROR_NOT_FOUND; adapter_index++)
		{
			Adapters.emplace_back(std::make_shared<DXGIGraphicsDevice>(adapter));
		}
		return;
	}
	// Else, fallback to DXGI1.1's EnumAdapters1
#endif

	// TODO : make sure that each adapter enumerated supports D3D12, follow Unreal Engine's logic (SafeTestD3D12CreateDevice)
	// Call D3D12CreateDevice with feature level 12, check SUCCEEDED
	// Make a bunch of check (shader model, resource tiers, wave ops, atomics)


	for (UINT adapter_index{ 0u }; Factory->EnumAdapters1(adapter_index, adapter.GetAddressOf()) != DXGI_ERROR_NOT_FOUND; adapter_index++)
	{
		Adapters.emplace_back(std::make_shared<DXGIGraphicsDevice>(adapter));
	}
}

void Earendil::D3D12GAL::D3D12GALService::InitializeD3D12Device()
{
	ASSERT_EQUAL(UsedAdapter, nullptr);

	if (D3D12Device != nullptr)
	{
		// Deinitialize previous D3D12Device
		LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "{} was called while a previous D3D12 device existed. Destroying it first.", __FUNCTION__);
		D3D12Device = nullptr;
	}

	std::shared_ptr<DXGIGraphicsDevice> dxgi_graphics_device{ GetPreferredGraphicsDeviceOrDefault() };

	if (dxgi_graphics_device == nullptr)
	{
		D3D12Device = nullptr;
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not initialize D3D12 device : the preferred graphics device returned by a call to 'GetPreferredGraphicsDeviceOrDefault' is nullptr or isn't a 'DXGIGraphicsDevice' (cast failed).");
		return;
	}

	ComPtr<ID3D12Device> d3d12_device{ nullptr };


	// If the DeviceFactory is nullptr (DirectX Agility SDK could not be initialized), create the D3D12 device using the global D3D12CreateDevice function
	if (DeviceFactory == nullptr)
	{
		LOG_WARN(::D3D12GAL::D3D12GAL_LOGGER, "Can't initialize D3D12 device using Agility SDK : Device Factory is nullptr. Using the global D3D12CreateDevice global function.");
		if (SUCCEEDED(D3D12CreateDevice(dxgi_graphics_device->GetDXGIAdapter().Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(d3d12_device.GetAddressOf()))))
		{
			D3D12Device = std::make_shared<D3D12GraphicsLogicalDevice>(d3d12_device, *dxgi_graphics_device);
			LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "Created D3D12 device on adapter '{}' using D3D12CreateDevice global function.", dxgi_graphics_device->GetDeviceDescription());
		}
		else
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not initialize D3D12 device (D3D12CreateDevice global function failed) : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
	}
	else
	{

		if (SUCCEEDED(DeviceFactory->CreateDevice(dxgi_graphics_device->GetDXGIAdapter().Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(d3d12_device.GetAddressOf()))))
		{
			D3D12Device = std::make_shared<D3D12GraphicsLogicalDevice>(d3d12_device, *dxgi_graphics_device);
			LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "Created D3D12 device on adapter '{}' using Agility SDK.", dxgi_graphics_device->GetDeviceDescription());
		}
		else
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not initialize D3D12 device (ID3D12DeviceFactory::CreateDevice failed) : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
	}

	if (D3D12Device)
	{
		UsedAdapter = dxgi_graphics_device;
	}

	InitializeResourceFormats();
}

void Earendil::D3D12GAL::D3D12GALService::DeinitializeDebugLayer()
{
	ASSERT_CALLED_ONCE();
	ComPtr<IDXGIDebug1> debug_controller{ nullptr };
	if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&debug_controller))))
	{
		HRESULT hr = debug_controller->ReportLiveObjects(DXGI_DEBUG_ALL, DXGI_DEBUG_RLO_FLAGS(DXGI_DEBUG_RLO_SUMMARY | DXGI_DEBUG_RLO_IGNORE_INTERNAL));
		if (FAILED(hr))
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Failed to call ReportLiveObjects on the IDXGIDebug1 instance : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
	}
	else
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Failed to get the IDXGIDebug1 Debug Interface : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}
}

void Earendil::D3D12GAL::D3D12GALService::DeinitializeAgilitySDK()
{
	// Do not use ASSERT_CALLED_ONCE();
	// DeinitializeAgilitySDK might be called from InitializeAgilitySDK if it fails,
	// and then later in the generic Deinitialize. We don't want to crash the program
	// because it was called more than once.

	// Release the ID3D12DeviceFactory instance
	if (DeviceFactory)
	{
		DeviceFactory = nullptr;
	}

	ComPtr<ID3D12SDKConfiguration> sdk_config{ nullptr };
	if (FAILED(D3D12GetInterface(CLSID_D3D12SDKConfiguration, IID_PPV_ARGS(sdk_config.GetAddressOf()))))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get ID3D12SDKConfiguration interface : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}

	ComPtr<ID3D12SDKConfiguration1> sdk_config_1{ nullptr };
	if (FAILED(sdk_config->QueryInterface(sdk_config_1.GetAddressOf())))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get ID3D12SDKConfiguration1 from ID3D12SDKConfiguration : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}

	sdk_config_1->FreeUnusedSDKs();
}

void Earendil::D3D12GAL::D3D12GALService::DeinitializeD3DState()
{
	DeinitializeD3D12Device();
	DeinitializeDXGIFactory();
}

void Earendil::D3D12GAL::D3D12GALService::DeinitializeD3D12Device()
{
	if (D3D12Device)
	{
		LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "Destroying D3D12Device instance ({}).", fmt::ptr(D3D12Device.get()));
		D3D12Device = nullptr;
	}
}

void Earendil::D3D12GAL::D3D12GALService::DeinitializeDXGIFactory()
{
	Adapters.clear();
	PreferredAdapter = std::monostate{};
	UsedAdapter = nullptr;
	DXGISupportsTearing = false;

	if (Factory)
	{
		// Unregister DXGI 1.6 adapters changed event
#if DXGI_MAX_VERSION >= 6
		ComPtr<IDXGIFactory7> factory_7{ nullptr };
		if (AdaptersChangedEventToken != 0 && SUCCEEDED(Factory->QueryInterface(IID_PPV_ARGS(factory_7.GetAddressOf()))))
		{
			if (FAILED(factory_7->UnregisterAdaptersChangedEvent(AdaptersChangedEventToken)))
			{
				LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Failed to unregister 'AdaptersChangedEvent' when deinitializing DXGI factory : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			}
			AdaptersChangedEventToken = 0;
			if (!CloseHandle(AdaptersChangedEvent))
			{
				LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Close 'AdapterChangedEvent' handle when deinitializing DXGI factory : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			}
			AdaptersChangedEvent = INVALID_HANDLE_VALUE;
		}
#endif

		// Release the IDXGIFactory instance
		Factory = nullptr;
	}

#if DXGI_MAX_VERSION >= 6
	// If the Factory is nullptr, then the event token and event handle should have been correctly reset too
	ASSERT_EQUAL(AdaptersChangedEventToken, 0);
	ASSERT_EQUAL(AdaptersChangedEvent, INVALID_HANDLE_VALUE);
#endif
}

void Earendil::D3D12GAL::D3D12GALService::TestDREDSupport()
{
	// Dummy
	ComPtr<ID3D12DeviceRemovedExtendedDataSettings1> dred_settings{ nullptr };

	// Try to test DRED support for Agility SDK Device Factory
	if (DeviceFactory)
	{
		this->SupportsDRED = SUCCEEDED(DeviceFactory->GetConfigurationInterface(CLSID_D3D12DeviceRemovedExtendedData, IID_PPV_ARGS(dred_settings.GetAddressOf())));
	}
	// If Agility SDK Device Factory is nullptr (for instance if Agility SDK isn't present), try it from DXGI Factory
	else if (Factory)
	{
		this->SupportsDRED = SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(dred_settings.GetAddressOf())));
	}
	else
	{
		LOG_WARN(::D3D12GAL::D3D12GAL_LOGGER, "Could not test DRED support because neither Agility SDK's device factory nor DXGI device were initialized.");
		this->SupportsDRED = false;
	}

	LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "DRED is supported : {}", this->SupportsDRED);
}

void Earendil::D3D12GAL::D3D12GALService::EnableDRED()
{
	ASSERT_CALLED_ONCE();
	ASSERT(this->DebugEnabled);

	// Implement DRED
	// See : https://microsoft.github.io/DirectX-Specs/d3d/DeviceRemovedExtendedData.html
	// See : https://learn.microsoft.com/en-us/windows/win32/direct3d12/use-dred

	if (SupportsDRED)
	{
		// ID3D12DeviceRemovedExtendedDataSettings1 is part of directx/d3d12.h
		ComPtr<ID3D12DeviceRemovedExtendedDataSettings1> dred_settings{ nullptr };


		// If available, get the DRED settings from the Agility SDK's device factory
		if (DeviceFactory)
		{
			if (FAILED(DeviceFactory->GetConfigurationInterface(CLSID_D3D12DeviceRemovedExtendedData, IID_PPV_ARGS(dred_settings.GetAddressOf()))))
			{
				LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get 'ID3D12DeviceRemovedExtendedDataSettings1' Config Interface (from Agility SDK) : '{}'.", Earendil::Windows::GetLastErrorCodeString());
				return;
			}
		}
		else
		{
			if (FAILED(D3D12GetDebugInterface(IID_PPV_ARGS(dred_settings.GetAddressOf()))))
			{
				LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get 'ID3D12DeviceRemovedExtendedDataSettings1' Debug Interface (from global D3D12GetDebugInterface) : '{}'.", Earendil::Windows::GetLastErrorCodeString());
				return;
			}
		}

		dred_settings->SetAutoBreadcrumbsEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
		dred_settings->SetBreadcrumbContextEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
		dred_settings->SetPageFaultEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
		dred_settings->SetWatsonDumpEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
		LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "Debug is enabled and D3D device supports DRED : enabled DRED (using Agility SDK : {}).", DeviceFactory != nullptr);
	}
	else
	{
		LOG_WARN(::D3D12GAL::D3D12GAL_LOGGER, "Tried to enable DRED but 'SupportsDRED' is false. Maybe feature detection hasn't been run yet.")
	}
}

void Earendil::D3D12GAL::D3D12GALService::LogDREDOutput()
{
	ASSERT_N_EQUAL(D3D12Device, nullptr);
	ASSERT_N_EQUAL(D3D12Device->GetD3D12Device(), nullptr);
	ASSERT_EQUAL(SupportsDRED, true);

	// Detailed documentation : https://microsoft.github.io/DirectX-Specs/d3d/DeviceRemovedExtendedData.html

	Microsoft::WRL::ComPtr<ID3D12DeviceRemovedExtendedData> dred_data{ nullptr };

	// If available, get the DRED data from the Agility SDK's device factory
	if (DeviceFactory)
	{
		if (FAILED(DeviceFactory->QueryInterface(IID_PPV_ARGS(dred_data.GetAddressOf()))))
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get 'ID3D12DeviceRemovedExtendedData' interface (from Agility SDK) : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return;
		}
	}
	else
	{
		if (FAILED(D3D12Device->GetD3D12Device()->QueryInterface(IID_PPV_ARGS(dred_data.GetAddressOf()))))
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get 'ID3D12DeviceRemovedExtendedData' from D3D12Device : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return;
		}
	}

	// TODO : try to get ID3D12DeviceRemovedExtendedData1

	D3D12_DRED_AUTO_BREADCRUMBS_OUTPUT dred_breadcrumbs_output;
	D3D12_DRED_PAGE_FAULT_OUTPUT dred_page_fault_output;
	
	if (FAILED(dred_data->GetAutoBreadcrumbsOutput(&dred_breadcrumbs_output)))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get DRED's auto breadcrumb output : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}

	if (FAILED(dred_data->GetPageFaultAllocationOutput(&dred_page_fault_output)))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get DRED's page fault output : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}

	BREAK_DEBUG();
}

std::shared_ptr<Earendil::D3D12GAL::DXGIGraphicsDevice> Earendil::D3D12GAL::D3D12GALService::GetPreferredGraphicsDeviceOrDefault() const
{
	// Adapters not initialized
	if (Factory == nullptr)
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get preferred or default graphics device as IDXGIFactory1 instance is nullptr.");
		return nullptr;
	}

	// If preferred adapter is directly set to a device
	if (std::holds_alternative<std::shared_ptr<Earendil::D3D12GAL::DXGIGraphicsDevice>>(PreferredAdapter))
	{
		return std::get<std::shared_ptr<Earendil::D3D12GAL::DXGIGraphicsDevice>>(PreferredAdapter);
	}
	else if (std::holds_alternative<Earendil::Graphics::GraphicsDeviceFilter>(PreferredAdapter))
	{
		return std::dynamic_pointer_cast<Earendil::D3D12GAL::DXGIGraphicsDevice>(FindBestMatchingDevice(std::get<Earendil::Graphics::GraphicsDeviceFilter>(PreferredAdapter)));
	}
	else
	{
		ASSERT(std::holds_alternative<std::monostate>(PreferredAdapter));

		if (!Adapters.empty())
		{
			return std::dynamic_pointer_cast<Earendil::D3D12GAL::DXGIGraphicsDevice>(GetGraphicsDeviceByIndex(0));
		}
		else
		{
			return std::dynamic_pointer_cast<Earendil::D3D12GAL::DXGIGraphicsDevice>(GetSoftwareGraphicsDevice());
		}
	}
}

bool Earendil::D3D12GAL::D3D12GALService::QueryAdapterChanged()
{
	ASSERT_N_EQUAL(Factory, nullptr);

#if DXGI_MAX_VERSION >= 6
	if (AdaptersChangedEvent != INVALID_HANDLE_VALUE)
	{
		// Here, dwMilliseconds 0, it doesn't wait (and doesn't block the thread, this is immediate polling)
		DWORD event_result = WaitForSingleObject(AdaptersChangedEvent, 0);

		// If event was signaled
		if (event_result == WAIT_OBJECT_0)
		{
			// The factory will have to be re-created. First, un-register the event.
			// This is how you would do it :
			//ComPtr<IDXGIFactory7> factory_7{ nullptr };
			//if (SUCCEEDED(Factory->QueryInterface(IID_PPV_ARGS(&factory_7))))
			//{
			//	if (FAILED(factory_7->UnregisterAdaptersChangedEvent(AdaptersChangedEventToken)))
			//	{
			//		// Log error
			//	}
			//	AdaptersChangedEventToken = 0;
			//	CloseHandle(AdaptersChangedEvent);
			//	AdaptersChangedEvent = INVALID_HANDLE_VALUE;
			//
			//}
			// --> This is handled if you call DeinitializeDXGIFactory in the calling code
			return true;
		}
		else
		{
			return false;
		}
	}
#endif
	// Fallback for pre-DXGI 1.6 or if the event is invalid

	// The old way of signaling an application to re-enumerate adapters is when IsCurrent returns false, the factory should be re-created
	return !Factory->IsCurrent();
}

bool Earendil::D3D12GAL::D3D12GALService::SupportsVariableRefreshRateTearingDisplay() const
{
	// This shouldn't be called while the factory isn't created yet
	ASSERT_N_EQUAL(Factory, nullptr);
	return DXGISupportsTearing;
}

Earendil::D3D12GAL::D3D12GALService* Earendil::D3D12GAL::D3D12GALService::GetInstance()
{
	return Instance;
}

void Earendil::D3D12GAL::D3D12GALService::InitializeResourceFormats()
{
	using namespace Earendil::Graphics;

	ResetAllFormatSupports();

	auto get_format_support = [this](DXGI_FORMAT Format) -> ResourceFormatUsageFlags
		{
			ResourceFormatUsageFlags supported_format_usage{ ResourceFormatUsageFlags::FORMAT_UNSUPPORTED };
			const D3D12_FEATURE_DATA_FORMAT_SUPPORT d3d_support{ this->GetD3DFormatSupport(Format) };

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_TEXTURE1D)
			{
				supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_1D;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_TEXTURE2D)
			{
				supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_2D;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_TEXTURE3D)
			{
				supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_3D;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_TEXTURECUBE)
			{
				supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_CUBE;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_RENDER_TARGET)
			{
				supported_format_usage |= ResourceFormatUsageFlags::RENDER_TARGET;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_DEPTH_STENCIL)
			{
				supported_format_usage |= ResourceFormatUsageFlags::DEPTH_STENCIL_TARGET;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_MULTISAMPLE_RENDERTARGET)
			{
				supported_format_usage |= ResourceFormatUsageFlags::MULTISAMPLE_RENDER_TARGET;
				// Must support single sample RT for MS RT to be supported
				ASSERT(supported_format_usage & ResourceFormatUsageFlags::RENDER_TARGET);
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_MULTISAMPLE_RESOLVE)
			{
				supported_format_usage |= ResourceFormatUsageFlags::MULTISAMPLE_RESOLVE;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_MIP)
			{
				supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_MIPMAPPING;
				// Must support at least one texture type
				ASSERT(!!(supported_format_usage & ResourceFormatUsageFlags::TEXTURE_1D)
					|| !!(supported_format_usage & ResourceFormatUsageFlags::TEXTURE_2D)
					|| !!(supported_format_usage & ResourceFormatUsageFlags::TEXTURE_3D)
					|| !!(supported_format_usage & ResourceFormatUsageFlags::TEXTURE_CUBE)
				);
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_SHADER_LOAD)
			{
				supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_OP_LOAD;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_SHADER_SAMPLE)
			{
				supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_OP_SAMPLE;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_SHADER_SAMPLE_COMPARISON)
			{
				supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_OP_SAMPLE_CMP;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_SHADER_GATHER)
			{
				supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_OP_GATHER;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_TYPED_UNORDERED_ACCESS_VIEW)
			{
				supported_format_usage |= ResourceFormatUsageFlags::UAV;
			}

			if (d3d_support.Support2 & D3D12_FORMAT_SUPPORT2_UAV_TYPED_LOAD)
			{
				supported_format_usage |= ResourceFormatUsageFlags::UAV_OP_TYPED_LOAD;
				ASSERT(supported_format_usage & ResourceFormatUsageFlags::UAV);
			}

			if (d3d_support.Support2 & D3D12_FORMAT_SUPPORT2_UAV_TYPED_STORE)
			{
				supported_format_usage |= ResourceFormatUsageFlags::UAV_OP_TYPED_STORE;
				ASSERT(supported_format_usage & ResourceFormatUsageFlags::UAV);
			}

			if (d3d_support.Support2 & D3D12_FORMAT_SUPPORT2_TILED)
			{
				supported_format_usage |= ResourceFormatUsageFlags::TILED;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_DISPLAY)
			{
				supported_format_usage |= ResourceFormatUsageFlags::DISPLAYABLE;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_BLENDABLE)
			{
				supported_format_usage |= ResourceFormatUsageFlags::FRAMEBUFFER_BLEND_COLOR;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_BUFFER)
			{
				supported_format_usage |= ResourceFormatUsageFlags::BUFFER;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_IA_VERTEX_BUFFER)
			{
				supported_format_usage |= ResourceFormatUsageFlags::IA_VERTEX_BUFFER;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_IA_INDEX_BUFFER)
			{
				supported_format_usage |= ResourceFormatUsageFlags::IA_INDEX_BUFFER;
			}

			if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_SO_BUFFER)
			{
				supported_format_usage |= ResourceFormatUsageFlags::STREAM_OUT_BUFFER;
			}

			ASSERT_N_EQUAL(supported_format_usage, ResourceFormatUsageFlags::FORMAT_UNSUPPORTED);
			return supported_format_usage;
		};

#define D3D12GAL_DEFINE_SUPPORT(EnumValue, BytesPerBlock, BlockX, BlockY, BlockZ, sRGB, DXGIEnum) SetFormatSupport((EnumValue), Earendil::Graphics::ResourceFormatInfo::SupportInfo{ (BytesPerBlock), (BlockX), (BlockY), (BlockZ), (sRGB), /*(ResourceFormatUsageFlags::FORMAT_UNSUPPORTED)*/ get_format_support(DXGIEnum), static_cast<std::uint32_t>(DXGIEnum) })

	D3D12GAL_DEFINE_SUPPORT(ResourceFormat::R8, 1, 1, 1, 1, false, DXGI_FORMAT_R8_TYPELESS);
	D3D12GAL_DEFINE_SUPPORT(ResourceFormat::R32G32B32A32, 16, 1, 1, 1, false, DXGI_FORMAT_R32G32B32A32_UINT);

#undef D3D12GAL_DEFINE_SUPPORT

	/*
	FOREACH_ResourceFormat([this](ResourceFormat Format)
		{
			const ResourceFormatInfo format_info{ this->GetFormatInfo(Format) };
			// Can't use format_info.IsSupported() as it will always return false because the usage flags contain ResourceFormatUsageFlags::FORMAT_UNSUPPORTED by default
			if (format_info.GetSupportInfo().has_value())
			{
				ResourceFormatUsageFlags supported_format_usage{ ResourceFormatUsageFlags::FORMAT_UNSUPPORTED };
				D3D12_FEATURE_DATA_FORMAT_SUPPORT d3d_support{ this->GetD3DFormatSupport(Format) };

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_TEXTURE1D)
				{
					supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_1D;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_TEXTURE2D)
				{
					supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_2D;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_TEXTURE3D)
				{
					supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_3D;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_TEXTURECUBE)
				{
					supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_CUBE;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_RENDER_TARGET)
				{
					supported_format_usage |= ResourceFormatUsageFlags::RENDER_TARGET;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_DEPTH_STENCIL)
				{
					supported_format_usage |= ResourceFormatUsageFlags::DEPTH_STENCIL_TARGET;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_MULTISAMPLE_RENDERTARGET)
				{
					supported_format_usage |= ResourceFormatUsageFlags::MULTISAMPLE_RENDER_TARGET;
					// Must support single sample RT for MS RT to be supported
					ASSERT(supported_format_usage & ResourceFormatUsageFlags::DEPTH_STENCIL_TARGET);
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_MULTISAMPLE_RESOLVE)
				{
					supported_format_usage |= ResourceFormatUsageFlags::MULTISAMPLE_RESOLVE;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_MIP)
				{
					supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_MIPMAPPING;
					// Must support at least one texture type
					ASSERT(!!(supported_format_usage & ResourceFormatUsageFlags::TEXTURE_1D)
						|| !!(supported_format_usage & ResourceFormatUsageFlags::TEXTURE_2D)
						|| !!(supported_format_usage & ResourceFormatUsageFlags::TEXTURE_3D)
						|| !!(supported_format_usage & ResourceFormatUsageFlags::TEXTURE_CUBE)
					);
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_SHADER_LOAD)
				{
					supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_OP_LOAD;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_SHADER_SAMPLE)
				{
					supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_OP_SAMPLE;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_SHADER_SAMPLE_COMPARISON)
				{
					supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_OP_SAMPLE_CMP;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_SHADER_GATHER)
				{
					supported_format_usage |= ResourceFormatUsageFlags::TEXTURE_OP_GATHER;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_TYPED_UNORDERED_ACCESS_VIEW)
				{
					supported_format_usage |= ResourceFormatUsageFlags::UAV;
				}

				if (d3d_support.Support2 & D3D12_FORMAT_SUPPORT2_UAV_TYPED_LOAD)
				{
					supported_format_usage |= ResourceFormatUsageFlags::UAV_OP_TYPED_LOAD;
					ASSERT(supported_format_usage & ResourceFormatUsageFlags::UAV);
				}

				if (d3d_support.Support2 & D3D12_FORMAT_SUPPORT2_UAV_TYPED_STORE)
				{
					supported_format_usage |= ResourceFormatUsageFlags::UAV_OP_TYPED_STORE;
					ASSERT(supported_format_usage & ResourceFormatUsageFlags::UAV);
				}

				if (d3d_support.Support2 & D3D12_FORMAT_SUPPORT2_TILED)
				{
					supported_format_usage |= ResourceFormatUsageFlags::TILED;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_DISPLAY)
				{
					supported_format_usage |= ResourceFormatUsageFlags::DISPLAYABLE;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_BLENDABLE)
				{
					supported_format_usage |= ResourceFormatUsageFlags::FRAMEBUFFER_BLEND_COLOR;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_BUFFER)
				{
					supported_format_usage |= ResourceFormatUsageFlags::BUFFER;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_IA_VERTEX_BUFFER)
				{
					supported_format_usage |= ResourceFormatUsageFlags::IA_VERTEX_BUFFER;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_IA_INDEX_BUFFER)
				{
					supported_format_usage |= ResourceFormatUsageFlags::IA_INDEX_BUFFER;
				}

				if (d3d_support.Support1 & D3D12_FORMAT_SUPPORT1_SO_BUFFER)
				{
					supported_format_usage |= ResourceFormatUsageFlags::STREAM_OUT_BUFFER;
				}

				ASSERT_N_EQUAL(supported_format_usage, ResourceFormatUsageFlags::FORMAT_UNSUPPORTED);
			}
		})*/
}

D3D12_FEATURE_DATA_FORMAT_SUPPORT Earendil::D3D12GAL::D3D12GALService::GetD3DFormatSupport(Earendil::Graphics::ResourceFormat Format) const
{
	ASSERT_N_EQUAL(D3D12Device, nullptr);

	const Earendil::Graphics::ResourceFormatInfo format_info{ GetFormatInfo(Format) };
	ASSERT(format_info.IsSupported());
	const Earendil::Graphics::ResourceFormatInfo::SupportInfo support_info{ format_info.GetSupportInfo().value()};
	const DXGI_FORMAT dxgi_format{ static_cast<DXGI_FORMAT>(support_info.PlatformAPIFormat) };

	D3D12_FEATURE_DATA_FORMAT_SUPPORT format_support{
		.Format = dxgi_format
	};

	// D3D12_FEATURE_FORMAT_INFO feature enum also exists, it only allows to get the number of planes
	if (FAILED(D3D12Device->GetD3D12Device()->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &format_support, sizeof(format_support))))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not check feature support for format {} : '{}'.", format_info.GetName(), Earendil::Windows::GetLastErrorCodeString());
		return format_support;
	}

	return format_support;
}

D3D12_FEATURE_DATA_FORMAT_SUPPORT Earendil::D3D12GAL::D3D12GALService::GetD3DFormatSupport(DXGI_FORMAT Format)
{
	D3D12_FEATURE_DATA_FORMAT_SUPPORT format_support{
		.Format = Format
	};

	// D3D12_FEATURE_FORMAT_INFO feature enum also exists, it only allows to get the number of planes
	if (FAILED(D3D12Device->GetD3D12Device()->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &format_support, sizeof(format_support))))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not check feature support for DXGI format : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return format_support;
	}

	return format_support;
}

bool Earendil::D3D12GAL::D3D12GALService::SupportsRuntimeDeviceRemoval() const
{
	return true;
}

void Earendil::D3D12GAL::D3D12GALService::BeforeRenderFrame()
{
	if (!Factory)
	{
		return;
	}

	// If this returns true, we need to re-create the IDXGIFactory, and re-enumerate the adapters
	if (QueryAdapterChanged())
	{
		LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "Graphics device changed, re-creating DXGI Factory and state.");
		// If any older Factory is still present, and/or registered events, release/close them first.
		// The factory is then re-created (first calling DeinitializeDXGIFactory), and the new adapters are enumerated.
		// All the previous adapters (including PreferredAdapter) are freed.
		InitializeD3DState();
	}
}