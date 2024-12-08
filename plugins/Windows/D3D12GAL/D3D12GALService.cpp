#include "D3D12GALService.h"

#include "DXGI/DXGIGraphicsDevice.h" // DXGIGraphicsDevice

#include <d3d12sdklayers.h> // ID3D12Debug
#include <dxgidebug.h> // IDXGIInfoQueue

using namespace Microsoft::WRL;

void Earendil::D3D12GAL::D3D12GALService::Initialize(bool DebugEnabled)
{
	this->DebugEnabled = DebugEnabled;

#if DXGI_MAX_VERSION >= 6
	// This must be called before device creation, otherwise it returns DXGI_ERROR_INVALID_CALL
	// If this function is called several times, it returns DXGI_ERROR_ALREADY_EXISTS

	// It doesn't matter which graphics API you use later (Vulkan, D3D).
	// TODO : move this to application code
	// TODO : check return value
	DXGIDeclareAdapterRemovalSupport();
#endif

	// These should only be called once per application
	InitializeAgilitySDKDeviceFactory();
	InitializeDebugLayer();

	// This will be called several times
	InitializeDXGIFactory();

	// Main logic should follow : https://github.com/microsoft/DirectX-Graphics-Samples/blob/master/Samples/Desktop/D3D12xGPU/src/D3D12xGPU.cpp

	// Before working with D3D API and creating the D3D device, we can enable experimental features
	// D3D12EnableExperimentalFeatures

	// Maybe expose a command-line argument to select the preferred adapter by index (or by name), instead of automatically choosing
	// Also allow to select the WARP device
	// Also allow to select GPU preference enum value

	// Unreal Engine builds a list of matching adapters, then select the first one by default

	// See : https://microsoft.github.io/DirectX-Specs/d3d/IndependentDevices.html
	// Instead of using D3D12EnableExperimentalFeatures and D3D12CreateDevice, favor ID3D12DeviceFactory and ID3D12SDKConfiguration1
	// It supports Agility SDK (which allows to package and distribute a certain newer D3D version within the program's DLLs ; if the user
	// has a newer D3D version, it uses the system's one, otherwise it uses the packaged DLLs).
	// It also supports multiple D3D12 devices created on the same DXGI adapter, and proper management of device removal.
	// New workflow :
	// D3D12GetInterface(<CLSID>)
	// The following CLSIDs are defined :

	// DEFINE_GUID(CLSID_D3D12Debug, 0xf2352aeb, 0xdd84, 0x49fe, 0xb9, 0x7b, 0xa9, 0xdc, 0xfd, 0xcc, 0x1b, 0x4f);
	// DEFINE_GUID(CLSID_D3D12Tools, 0xe38216b1, 0x3c8c, 0x4833, 0xaa, 0x09, 0x0a, 0x06, 0xb6, 0x5d, 0x96, 0xc8);
	// DEFINE_GUID(CLSID_D3D12DeviceRemovedExtendedData, 0x4a75bbc4, 0x9ff4, 0x4ad8, 0x9f, 0x18, 0xab, 0xae, 0x84, 0xdc, 0x5f, 0xf2);
	// DEFINE_GUID(CLSID_D3D12SDKConfiguration, 0x7cda6aca, 0xa03e, 0x49c8, 0x94, 0x58, 0x03, 0x34, 0xd2, 0x0e, 0x07, 0xce);
	// They correspond, respectively, to the following interfaces.

	// ID3D12Debug interface
	// ID3D12Tools interface
	// ID3D12DeviceRemovedExtendedDataSettings interface
	// ID3D12SDKConfiguration interface

	// Get the ID3D12SDKConfiguration interface
	// Create a ID3D12DeviceFactory : ID3D12SDKConfiguration1::CreateDeviceFactory
	// Configure it further with ID3D12DeviceFactory::GetConfigInterface(<CLSID>) and one of the 3 first GUIDs (Debug, Tools, DeviceRemovedExtendedDataSettings)
	// The settings will only be applied to this specific device factory. To apply to all (current and future) device factories : ApplyToGlobalState.
	// Call InitializeFromGlobalState to initialize from already set global set (and to use experimental features!!!), by default any ID3D12DeviceFactory will be default-initialized.
	// Call ID3D12DeviceFactory::CreateDevice

	// Loaded through Agility SDK DLL
	/*if (DeviceFactory)
	{
		DeviceFactory->CreateDevice(...);
	}
	else
	{
		D3D12CreateDevice()
	}*/
	// See : https://github.com/godotengine/godot/blob/bbc54692c05ff6a85a6aeefbf5b9c87de91983d8/drivers/d3d12/rendering_device_driver_d3d12.cpp#L6299


}

void Earendil::D3D12GAL::D3D12GALService::Deinitialize()
{
	DeinitializeDXGIFactory();
	DeinitializeDebugLayer();
	// TODO : assert Factory == nullptr
}

std::shared_ptr<Earendil::Graphics::IGraphicsDevice> Earendil::D3D12GAL::D3D12GALService::GetGraphicsDeviceByIndex(std::size_t Index) const
{
	if (Index >= GetGraphicsDevicesCount())
	{
		// TODO : log error
		return nullptr;
	}
	return Adapters[Index];
}

std::shared_ptr<Earendil::Graphics::IGraphicsDevice> Earendil::D3D12GAL::D3D12GALService::GetSoftwareGraphicsDevice() const
{
	// TODO : lazily create WARP device (if (SoftwareDevice == nullptr) Adapter->EnumWARPAdapter(...))
	return std::shared_ptr<Earendil::Graphics::IGraphicsDevice>();
}

std::size_t Earendil::D3D12GAL::D3D12GALService::GetGraphicsDevicesCount() const
{
	return Adapters.size();
}

void Earendil::D3D12GAL::D3D12GALService::SetPreferredGraphicsDevice(std::shared_ptr<Earendil::Graphics::IGraphicsDevice> GraphicsDevice)
{
	if (GraphicsDevice == nullptr)
	{
		PreferredAdapter = nullptr;
		return;
	}

	// TODO : only define this in debug
	
	if (auto it = std::find(Adapters.begin(), Adapters.end(), GraphicsDevice); it == Adapters.end())
	{
		// TODO : log error, unknown adapter
		return;
	}

	PreferredAdapter = std::dynamic_pointer_cast<DXGIGraphicsDevice>(GraphicsDevice);

}

Earendil::App::WindowHandle Earendil::D3D12GAL::D3D12GALService::GetWindow() const
{
	if (Factory)
	{
		HWND window_handle{ nullptr };
		if (FAILED(Factory->GetWindowAssociation(&window_handle)))
		{
			// TODO : log error from GetLastError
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
	// This is useful for applications that don't wan't the default DXGI behaviour when going into fullscreen, and prefer to handle it themselves.

	if (Window)
	{
		if (FAILED(Factory->MakeWindowAssociation(static_cast<HWND>(Window), 0)))
		{
			// TODO : log error from GetLastError
			return false;
		}
		return true;
	}
	else
	{
		// If the window handle is nullptr, then the "Flags" parameter has to be 0.
		if (FAILED(Factory->MakeWindowAssociation(nullptr, 0)))
		{
			// TODO : log error from GetLastError
			return false;
		}
		return true;
	}
	return false;
}

void Earendil::D3D12GAL::D3D12GALService::InitializeAgilitySDKDeviceFactory()
{
	if (DeviceFactory)
	{
		// TODO : deinitialize
		DeviceFactory = nullptr;
	}

	// TODO : assert DeviceFactory == nullptr
	
	// See documentation : https://github.com/microsoft/DirectX-Specs/blob/master/d3d/D3D12Redistributable.md
	// Each app can now distribute their own version of D3D12Core.dll with the app files. This way, the program can have a newer, more
	// up to date D3D than what is installed on the host system.
	// D3D12.dll is just a light loader, installed on the OS, which tries to load the most recent D3D12Core.dll (either from the program's files or the OS
	// installed DirectX files, depending on which is more up to date).
	// To export to the D3D runtime which version we're using, we need to export those symbols FROM THE MAIN EXECUTABLE MODULE, NOT THIS DLL :
	// extern "C" { _declspec(dllexport) extern const UINT D3D12SDKVersion = D3D12_SDK_VERSION; }
	// extern "C" { _declspec(dllexport) extern const char *D3D12SDKPath = u8".\\D3D12\\"; }
	// ^ UTF-8 string path specifying which directory, within the application files, relative to the main executable, contains D3D12Core.dll, D3D12SDKLayers.dll...
	
	// Instead of defining the version using a magic constant, use D3D12_SDK_VERSION, provided in "d3d12.h"

	// This is unfortunate, but we'll have define and export in the main Windows entry point definition file.
	
	


	// Instead of statically linking agains D3D12.dll, we can also load it dynamically, and get the symbol "D3D12GetInterface"
	// and store it using the function pointer type PFN_D3D12_GET_INTERFACE defined in "d3d12.h"
	// This is what godot does. It avoids having to statically link against D3D12, which will crash if the DLL is not found in the host
	// system. Here, since we have our own separate module, this is fine.
	
	// We need to get a specific D3D12 interface, defined by their class GUID.
	// The following CLSIDs are defined :

	// DEFINE_GUID(CLSID_D3D12Debug, 0xf2352aeb, 0xdd84, 0x49fe, 0xb9, 0x7b, 0xa9, 0xdc, 0xfd, 0xcc, 0x1b, 0x4f);
	// DEFINE_GUID(CLSID_D3D12Tools, 0xe38216b1, 0x3c8c, 0x4833, 0xaa, 0x09, 0x0a, 0x06, 0xb6, 0x5d, 0x96, 0xc8);
	// DEFINE_GUID(CLSID_D3D12DeviceRemovedExtendedData, 0x4a75bbc4, 0x9ff4, 0x4ad8, 0x9f, 0x18, 0xab, 0xae, 0x84, 0xdc, 0x5f, 0xf2);
	// DEFINE_GUID(CLSID_D3D12SDKConfiguration, 0x7cda6aca, 0xa03e, 0x49c8, 0x94, 0x58, 0x03, 0x34, 0xd2, 0x0e, 0x07, 0xce);
	// They correspond, respectively, to the following interfaces.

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
		// TODO : log error
		return;
	}
	// ID3D12SDKConfiguration by itself is useless. It only defines one method : SetSDKVersion.
	// This method is only available in Windows Developer Mode, and can be called before device creation (otherwise the device gets removed)
	// to override the D3D12Core.dll path. If the OS version is more recent, this doesn't have an effect, the OS version will be used.
	// This is for development purposes only.


	ComPtr<ID3D12SDKConfiguration1> sdk_config_1{ nullptr };
	if (FAILED(sdk_config->QueryInterface(sdk_config_1.GetAddressOf())))
	{
		// TODO : log error
		return;
	}

	// You have to pass in the desired SDK version and provide a redistribuable search path, relative to the main executable.
	// These should be the same as the ones exported in the main application.
	if (FAILED(sdk_config_1->CreateDeviceFactory(4, ".\\D3D12\\", IID_PPV_ARGS(DeviceFactory.GetAddressOf()))))
	{
		// TODO : log error
		return;
	}

	// TODO : assert DeviceFactory != nullptr

	// Make all current and future debug interface changes visible to other device factories, by storing them in the global state.
	if (FAILED(DeviceFactory->ApplyToGlobalState()))
	{
		// TODO : proper deinitialization
		DeviceFactory = nullptr;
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
	}
	// Other error
	else if (FAILED(hr))
	{
		// TODO : log error
		DeviceFactory = nullptr;
		return;
	}

	// Here, before device creation, we can set flags, of enum type D3D12_DEVICE_FACTORY_FLAGS.
	// It doesn't affect already created devices.
	// DeviceFactory->SetFlags()
	// This is mostly to handle what to do if another device has already been created and the driver doesn't support independant devices
	// (only singletons like in the old D3D12CreateDevice API).

	// Now we're ready to create the D3D12 device

	// ComPtr<ID3D12Device> d3d12_device{ nullptr };
	// DeviceFactory->CreateDevice(nullptr, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(d3d12_device.GetAddressOf()));

	// See : https://github.com/EpicGames/UnrealEngine/blob/1308e62273a620dd4584b830f6b32cd8200c2ad3/Engine/Source/Runtime/D3D12RHI/Private/D3D12Adapter.cpp#L408
	// See : https://github.com/godotengine/godot/blob/bbc54692c05ff6a85a6aeefbf5b9c87de91983d8/drivers/d3d12/rendering_context_driver_d3d12.cpp#L104
	// See : https://github.com/andrejnau/FlyCube/blob/c05555f8f2b7a6fbc2bb07587a6adbf19653505c/src/FlyCube/Instance/DXInstance.cpp#L29
}

void Earendil::D3D12GAL::D3D12GALService::InitializeDebugLayer()
{
	if (DebugEnabled)
	{
		ComPtr<ID3D12Debug> debug_controller{ nullptr };
		if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(debug_controller.GetAddressOf()))))
		{
			// It must be called before the D3D12 device is created, otherwise the D3D12 device will be removed
			debug_controller->EnableDebugLayer();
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
			// Break on corruption and errors
			dxgi_info_queue->SetBreakOnSeverity(DXGI_DEBUG_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_ERROR, true);
			dxgi_info_queue->SetBreakOnSeverity(DXGI_DEBUG_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_CORRUPTION, true);
		}

		ComPtr<ID3D12Debug1> debug_controller_1{ nullptr };
		if (SUCCEEDED(debug_controller->QueryInterface(IID_PPV_ARGS(debug_controller_1.GetAddressOf()))))
		{
			debug_controller_1->SetEnableGPUBasedValidation(true);
		}
#endif
	}
}

void Earendil::D3D12GAL::D3D12GALService::InitializeDXGIFactory()
{

	// Factory can be non-nullptr, it will be freed
	if (Factory)
	{
		DeinitializeDXGIFactory();
	}

#if DXGI_MAX_VERSION >= 3
	IDXGIFactory2 *factory{ nullptr };
	// If DXGI 1.3+, use CreateDXGIFactory2

	// As of now, the only flags available are
	// 0 : no flag set
	// DXGI_CREATE_FACTORY_DEBUG (0x01) : enable debug
	// Source : https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_3/nf-dxgi1_3-createdxgifactory2
	// The debug flag is automatically set if a factory is implicitely created or by a call to D3D12CreateDevice with D3D12_CREATE_DEVICE_DEBUG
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
			// TODO : assert AdaptersChangedEvent == INVALID_HANDLE_VALUE
			// CreateEvent returns NULL on failure
			AdaptersChangedEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
			if (AdaptersChangedEvent == NULL)
			{
				// TODO : log error ThrowIfFailed(HRESULT_FROM_WIN32(GetLastError()));
			}
			else
			{
				if (FAILED(factory_7->RegisterAdaptersChangedEvent(AdaptersChangedEvent, &AdaptersChangedEventToken)))
				{
					// TODO : log error
				}
			}
		}
#endif

		InitializeAdapters();
	}
	else
	{
		// TODO : log error
	}
}

void Earendil::D3D12GAL::D3D12GALService::InitializeAdapters()
{
	// There is no difference in functionality between EnumAdapters and EnumAdapters1.
	// It is preferred to used EnumAdapters1, since most of the code is working with DXGI1.1+ interfaces.
	// By convention, adapter with index 0 is always the one with the output on which the desktop primary is displayed

	// TODO : assert Factory != nullptr

	// TODO : assert Adapters.size() == 0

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
	// Make a bunch of check (shader model, resource tiers, wave ops, atomtics)


	for (UINT adapter_index{ 0u }; Factory->EnumAdapters1(adapter_index, adapter.GetAddressOf()) != DXGI_ERROR_NOT_FOUND; adapter_index++)
	{
		Adapters.emplace_back(std::make_shared<DXGIGraphicsDevice>(adapter));
	}
}

void Earendil::D3D12GAL::D3D12GALService::InitializeD3D12Device()
{
	if (D3D12Device != nullptr)
	{
		// Deinitialize D3D12Device
		D3D12Device = nullptr;

	}

	if (DeviceFactory == nullptr)
	{
		// TODO : log error
		return;
	}

	std::shared_ptr<Earendil::Graphics::IGraphicsDevice> preferred_graphics_device{ GetPreferredGraphicsDeviceOrDefault() };

	if (preferred_graphics_device == nullptr)
	{
		D3D12Device = nullptr;
		return;
	}

	std::shared_ptr<DXGIGraphicsDevice> dxgi_graphics_device{ std::dynamic_pointer_cast<DXGIGraphicsDevice>(preferred_graphics_device) };
	
	if (dxgi_graphics_device == nullptr)
	{
		D3D12Device = nullptr;
		// TODO : log cast failed, incorrect IGraphicsDevice type
		return;
	}

	ComPtr<ID3D12Device> d3d12_device{ nullptr };
	if (SUCCEEDED(DeviceFactory->CreateDevice(dxgi_graphics_device->GetDXGIAdapter().Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(d3d12_device.GetAddressOf()))))
	{
		D3D12Device = d3d12_device;
	}
	else
	{
		// TODO : log error
	}
}

void Earendil::D3D12GAL::D3D12GALService::DeinitializeDebugLayer()
{
	ComPtr<IDXGIDebug1> debug_controller{ nullptr };
	if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&debug_controller))))
	{
		HRESULT hr = debug_controller->ReportLiveObjects(DXGI_DEBUG_ALL, DXGI_DEBUG_RLO_FLAGS(DXGI_DEBUG_RLO_SUMMARY | DXGI_DEBUG_RLO_IGNORE_INTERNAL));
		if (FAILED(hr))
		{
			// TODO : log error
		}
	}
}

void Earendil::D3D12GAL::D3D12GALService::DeinitializeDXGIFactory()
{
	// TODO : assert Factory != nullptr
	// Unregister DXGI 1.6 adapters changed event

#if DXGI_MAX_VERSION >= 6
	ComPtr<IDXGIFactory7> factory_7{ nullptr };
	if (AdaptersChangedEventToken != 0 && SUCCEEDED(Factory->QueryInterface(IID_PPV_ARGS(factory_7.GetAddressOf()))))
	{
		if (FAILED(factory_7->UnregisterAdaptersChangedEvent(AdaptersChangedEventToken)))
		{
			// TODO : log error
		}
		AdaptersChangedEventToken = 0;
		CloseHandle(AdaptersChangedEvent);
		AdaptersChangedEvent = INVALID_HANDLE_VALUE;
	}
#endif

	Adapters.clear();
	PreferredAdapter = nullptr;


	// Release the IDXGIFactory instance
	Factory = nullptr;
	// Release the ID3D12DeviceFactory instance
	DeviceFactory = nullptr;
}

std::shared_ptr<Earendil::Graphics::IGraphicsDevice> Earendil::D3D12GAL::D3D12GALService::GetPreferredGraphicsDeviceOrDefault() const
{
	// Adapters not initialized
	if (Factory == nullptr)
	{
		// TODO : log error
		return nullptr;
	}

	if (!Adapters.empty())
	{
		return GetGraphicsDeviceByIndex(0);
	}
	else
	{
		return GetSoftwareGraphicsDevice();
	}
}

bool Earendil::D3D12GAL::D3D12GALService::QueryAdapterChanged()
{
	// TODO : assert Factory != nullptr

#if DXGI_MAX_VERSION >= 6
	if (AdaptersChangedEvent != INVALID_HANDLE_VALUE)
	{
		// Here, dwMilliseconds 0, it doesn't wait (and doesn't block the thread, this is immediate polling)
		DWORD event_result = WaitForSingleObject(AdaptersChangedEvent, 0);

		// If event was signaled
		if (event_result == WAIT_OBJECT_0)
		{
			// The factory will have to be re-created. First, un-register the event.
			//ComPtr<IDXGIFactory7> factory_7{ nullptr };
			//if (SUCCEEDED(Factory->QueryInterface(IID_PPV_ARGS(&factory_7))))
			//{
			//	if (FAILED(factory_7->UnregisterAdaptersChangedEvent(AdaptersChangedEventToken)))
			//	{
			//		// TODO : log error
			//	}
			//	AdaptersChangedEventToken = 0;
			//	CloseHandle(AdaptersChangedEvent);
			//	AdaptersChangedEvent = INVALID_HANDLE_VALUE;
			//
			//}
			// This is handled if you call DeinitializeDXGIFactory

			return true;
		}
	}
#endif

	// The old way of signaling an application to re-enumerate adapters is when IsCurrent returns false, the factory should be re-created
	return !Factory->IsCurrent();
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
		// If any older Factory is still present, and/or registered events, release/close them first.
		// The factory is then re-created, and the new adapters are enumerated.
		InitializeDXGIFactory();
	}
}

bool Earendil::D3D12GAL::D3D12GALService::IsDebugEnabled() const
{
	return DebugEnabled;
}
