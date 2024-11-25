#include "D3D12GALService.h"

#include "DXGI/DXGIGraphicsDevice.h" // DXGIGraphicsDevice

#include <d3d12sdklayers.h> // ID3D12Debug
#include <dxgidebug.h> // IDXGIInfoQueue

using namespace Microsoft::WRL;

void Earendil::D3D12GAL::D3D12GALService::Initialize(bool DebugEnabled)
{
	this->DebugEnabled = DebugEnabled;
	InitializeDebugLayer();
	InitializeDXGIFactory();

	// Before working with D3D API and creating the D3D device, we can enable experimental features
	// D3D12EnableExperimentalFeatures

	// Maybe expose a command-line argument to select the preferred adapter by index (or by name), instead of automatically choosing
	// Also allow to select the WARP device
	// Also allow to select GPU preference enum value

	// Unreal Engine builds a list of matching adapters, then select the first one by default
}

void Earendil::D3D12GAL::D3D12GALService::Deinitialize()
{
	DeinitializeDXGIFactory();
	DeinitializeDebugLayer();
	// TODO : assert Factory == nullptr
}

std::shared_ptr<Earendil::Graphics::IGraphicsDevice> Earendil::D3D12GAL::D3D12GALService::GetGraphicsDeviceByIndex(std::size_t Index) const
{
	return Adapters[Index];
}

std::shared_ptr<Earendil::Graphics::IGraphicsDevice> Earendil::D3D12GAL::D3D12GALService::GetSoftwareDevice()
{
	// TODO : lazily create WARP device (if (SoftwareDevice == nullptr) Adapter->EnumWARPAdapter(...))
	return std::shared_ptr<Earendil::Graphics::IGraphicsDevice>();
}

std::size_t Earendil::D3D12GAL::D3D12GALService::GetGraphicsDevicesCount() const
{
	return Adapters.size();
}

void *Earendil::D3D12GAL::D3D12GALService::GetWindow() const
{
	return nullptr;
}

bool Earendil::D3D12GAL::D3D12GALService::SetWindow(void *Window)
{
	return false;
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

	// Release the IDXGIFactory instance
	Factory = nullptr;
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
