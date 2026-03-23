#include "D3D12GALService.h"

#include "D3D12GAL.h" // D3D12GAL_LOGGER
#include "D3D12GraphicsLogicalDevice.h" // D3D12GraphicsLogicalDevice
#include "DXGI/DXGIGraphicsDevice.h" // DXGIGraphicsDevice
#include "DXGI/DXGIUtils.h" // SwapChainCreationSettingsToDXGI
#include "DXGI/DXGIOutputDevice.h" // DXGIOutputDevice
#include "DXGI/DXGISwapChain.h" // DXGISwapChain
#include <common/Logger.h> // LOG_DEBUG, LOG_INFO, LOG_ERROR_BREAK, LOG_WARN
#include <common/Asserts.h> // ASSERT_CALLED_ONCE, ASSERT_N_EQUAL, ASSERT_EQUAL
#include <common/Utils_Windows.h> // GetLastErrorCodeString
#include <d3d12sdklayers.h> // ID3D12Debug, ID3D12Debug1
#include <dxgidebug.h> // IDXGIInfoQueue

// Also link against dwmapi.lib
#include <dwmapi.h> // DwmIsCompositionEnabled

#include <initializer_list> // std::initializer_list
#include <utility> // std::to_underlying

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
	// TODO : check if this makes, sense, we could have DebugEnabled set to true even if EARENDIL_DEBUG is not defined
	this->DebugEnabled = false;

	LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "Setting up D3D12 service. Debug enabled : {}.", this->DebugEnabled);

	// --- Agility SDK and debug feature initialization

	// These should only be called once per application
	InitializeAgilitySDK();

	// DXGI 1.6 added DXGIDeclareAdapterRemovalSupport();
	// It doesn't matter which graphics API you use later (Vulkan, D3D), since it's at DXGI level.
	// That's why the call was moved to Application_Windows.cpp.

	// --- Debug features setup

#if defined(EARENDIL_DEBUG)
	if (this->DebugEnabled)
	{
		InitializeDebugLayer();

		// Initializes this->SupportsDRED
		TestDREDSupport();
		if (this->SupportsDRED)
		{
			EnableDRED();
		}
		this->DebugEnabled = true;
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
#if DXGI_MAX_VERSION >= 2
	ASSERT_EQUAL(WindowOcclusionEvent, INVALID_HANDLE_VALUE);
	ASSERT_EQUAL(WindowOcclusionEventToken, 0);
#endif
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
	if (SoftwareAdapter)
	{
		return SoftwareAdapter;
	}

	if (!Adapters.empty())
	{
		for (std::size_t i{ 0 }; i < GetGraphicsDevicesCount(); ++i)
		{
			if (std::shared_ptr<Earendil::Graphics::IGraphicsDevice> device{ GetGraphicsDeviceByIndex(i) }; device && device->GetDeviceType() == Earendil::Graphics::GraphicsDeviceType::SOFTWARE)
			{
				SoftwareAdapter = std::dynamic_pointer_cast<Earendil::D3D12GAL::DXGIGraphicsDevice>(device);
				return SoftwareAdapter;
			}
		}
	}
#if DXGI_MAX_VERSION >= 4
	ASSERT_N_EQUAL(Factory, nullptr);
	

	ComPtr<IDXGIFactory4> factory_4{ nullptr };
	if (SUCCEEDED(Factory->QueryInterface(IID_PPV_ARGS(factory_4.GetAddressOf()))))
	{
		ComPtr<IDXGIAdapter> warp_adapter{ nullptr };
		if (SUCCEEDED(factory_4->EnumWarpAdapter(IID_PPV_ARGS(warp_adapter.GetAddressOf()))))
		{
			ComPtr<IDXGIAdapter1> warp_adapter_1{ nullptr };
			if (SUCCEEDED(warp_adapter->QueryInterface(warp_adapter_1.GetAddressOf())))
			{
				SoftwareAdapter = std::make_shared<DXGIGraphicsDevice>(warp_adapter_1);
				return SoftwareAdapter;
			}
			else
			{
				LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get get WARP IDXGIAdapter1 from WARP IDXGIAdapter : '{}'.", Earendil::Windows::GetLastErrorCodeString());
				return nullptr;
			}
		}
		else
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get get WARP adapter from IDXGIFactory4 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return nullptr;
		}
	}
	else
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get IDXGIFactory4 from IDXGIfactory1 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return nullptr;
	}
#endif

	LOG_DEBUG(::D3D12GAL::D3D12GAL_LOGGER, "Software graphics device is not supported.");
	return nullptr;
}

std::size_t Earendil::D3D12GAL::D3D12GALService::GetGraphicsDevicesCount() const
{
	return Adapters.size();
}

std::shared_ptr<Earendil::Graphics::IGraphicsDevice> Earendil::D3D12GAL::D3D12GALService::GetUsedGraphicsDevice() const
{
	return UsedAdapter;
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
		const std::string& searched_description{ Filter.Description.value() };
		for (std::size_t i{ 0 }; i < GetGraphicsDevicesCount(); ++i)
		{
			std::shared_ptr<Earendil::Graphics::IGraphicsDevice> device{ GetGraphicsDeviceByIndex(i) };
			ASSERT_N_EQUAL(device, nullptr);
			if (device->GetDeviceDescription() == searched_description)
			{
				return device;
			}
		}
		return nullptr;
	}

	if (Filter.Vendor.has_value())
	{
		const Earendil::Graphics::GraphicsDeviceVendor searched_vendor{ Filter.Vendor.value() };
		for (std::size_t i{ 0 }; i < GetGraphicsDevicesCount(); ++i)
		{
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

Earendil::Graphics::ResourceFormatValueFlags Earendil::D3D12GAL::D3D12GALService::GetBestSupportedSwapchainFormatValue() const
{
	return Earendil::Graphics::ResourceFormatValueFlags::UNORM;
}

// TODO : move to DXGISwapChain constructor
std::shared_ptr<Earendil::Graphics::ISwapChain> Earendil::D3D12GAL::D3D12GALService::CreateSwapChain(const Earendil::Graphics::SwapChainCreationSettings& Settings)
{
	using Earendil::Graphics::SwapChainCreationFlags;

	ASSERT_N_EQUAL(Factory, nullptr);
	ASSERT_N_EQUAL(D3D12Device, nullptr);
	ASSERT_N_EQUAL(UsedAdapter, nullptr);
	ASSERT(Settings.BufferSettings.IsValid());
	// The window handle must be valid whether we are using CreateSwapChainForHwnd or CreateSwapChain
	ASSERT_N_EQUAL(Settings.Window, nullptr);
	
	const Earendil::Graphics::ResourceFormatInfo& format_info{ GetFormatInfo(Settings.BufferSettings.Format.FormatLayout) };
	ASSERT(format_info.IsSupported());

	// TODO : make utility functions in ResourceFormatInfo
	const Earendil::Graphics::ResourceFormatInfo::SupportInfo support_info{ format_info.GetSupportInfo().value() };
	auto resource_format_support{ support_info.PlatformAPIFormatPerValueType.find(Settings.BufferSettings.Format.ValueType) };
	ASSERT(resource_format_support != support_info.PlatformAPIFormatPerValueType.end());
	const Earendil::Graphics::ResourceFormatUsageFlags resource_usage_flags{ resource_format_support->second.first };
	ASSERT(resource_usage_flags & Earendil::Graphics::ResourceFormatUsageFlags::DISPLAYABLE);

	if (!Earendil::Graphics::SwapChainPresentTypeHelper::IsPresentTypeFlip(Settings.PresentType))
	{
		LOG_WARN(::D3D12GAL::D3D12GAL_LOGGER, "Requested swap chain present type is a not a flip mode. This might be less performant.");
	}
	else
	{
		// If using FLIP mode, at least two buffers are needed
		ASSERT(Settings.BufferSettings.BufferCount >= 2);
	}

	if (Settings.ScreenState == Earendil::Graphics::ScreenMode::FULLSCREEN_EXCLUSIVE)
	{
		LOG_WARN(::D3D12GAL::D3D12GAL_LOGGER, "Creating a fullscreen exclusive swapchain is not recommended (see https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgiswapchain-setfullscreenstate#remarks).");
	}

	// We need to create a mutable copy, so that some extra flags can be added/removed automatically
	Earendil::Graphics::SwapChainCreationSettings settings_copy{ Settings };

	// If any alpha mode other than SwapChainAlphaMode::IGNORE_ALPHA is set, check that the swapchain has the OVERLAY creation flag.
	// These flags are not allowed for HWND swapchains (only for DirectComposition or CoreWindow swapchain).
	if (settings_copy.Alpha.has_value() && settings_copy.Alpha.value() != Earendil::Graphics::SwapChainAlphaMode::IGNORE_ALPHA)
	{
		ASSERT(HasFlag(settings_copy.CreationFlags, SwapChainCreationFlags::OVERLAY));
	}

	// If tearing/VRR is requested but not supported
	if (HasFlag(settings_copy.CreationFlags, SwapChainCreationFlags::ALLOW_TEARING_IF_SUPPORTED))
	{
		if (!DXGISupportsTearing)
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Requested tearing for swap chain creation but tearing is not supported on this graphics device : '{}'.", UsedAdapter->GetDeviceDescription());

			// Remove the flag
			settings_copy.CreationFlags &= ~std::to_underlying(SwapChainCreationFlags::ALLOW_TEARING_IF_SUPPORTED);
		}
	}

#if DXGI_MAX_VERSION >= 2
	Microsoft::WRL::ComPtr<IDXGIFactory2> factory_2{ nullptr };
	Microsoft::WRL::ComPtr<IDXGISwapChain1> swap_chain1{ nullptr };

	Factory->QueryInterface(IID_PPV_ARGS(factory_2.GetAddressOf()));

	// Support for overlay composited swapchain, hardware accelerated with MPO if available
	if (HasFlag(settings_copy.CreationFlags, SwapChainCreationFlags::OVERLAY))
	{
		::BOOL dwm_composition_enabled{ false };

		[[likely]]
		if (Earendil::Windows::IsRuntimeVersionGreaterOrEqual(Earendil::Windows::Versions::WIN_8))
		{
			// As of Windows 8 and above, DWM composition is always enabled, no need to check with DwmIsCompositionEnabled
			dwm_composition_enabled = true;
		}
		if (Earendil::Windows::IsRuntimeVersionGreaterOrEqual(Earendil::Windows::Versions::WIN_VISTA))
		{
			
			if (FAILED(::DwmIsCompositionEnabled(&dwm_composition_enabled)))
			{
				LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "DwmIsCompositionEnabled failed. Assuming composition is not supported.");
			}
		}
		else
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "DwmIsCompositionEnabled is not available on pre-Vista systems. Assuming composition is not supported.");
		}
		

		if (!dwm_composition_enabled)
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "DWM doesn't support composition. Can not create OVERLAY swapchain.");
			return nullptr;
		}

		bool hardware_overlay_support{ false };

		const Earendil::Graphics::IGraphicsDevice& logical_device{ D3D12Device->GetUnderlyingGraphicsDevice() };
		// If provided restricted output, just check this one
		if (!settings_copy.RestrictedOutput.expired())
		{
			std::shared_ptr<Earendil::D3D12GAL::DXGIOutputDevice> dxgi_output{ std::dynamic_pointer_cast<Earendil::D3D12GAL::DXGIOutputDevice>(settings_copy.RestrictedOutput.lock()) };
			ASSERT_N_EQUAL(dxgi_output, nullptr);

			// TODO : this is just for performance recommendation but overlay should be created either way
			if (!dxgi_output->SupportsHardwareMultiplaneOverlayComposition(settings_copy.BufferSettings.Format))
			{
				hardware_overlay_support = false;
			}
			else if (!hardware_overlay_support)
			{
				hardware_overlay_support = true;
			}
		}
		else
		{
			// Check all outputs
			for (std::size_t output_index{ 0 }; output_index < logical_device.GetGraphicsOutputDevicesCount(); ++output_index)
			{
				std::shared_ptr<Earendil::D3D12GAL::DXGIOutputDevice> dxgi_output{ std::dynamic_pointer_cast<Earendil::D3D12GAL::DXGIOutputDevice>(logical_device.GetGraphicsOutputDeviceByIndex(output_index)) };
				ASSERT_N_EQUAL(dxgi_output, nullptr);


				if (!dxgi_output->SupportsHardwareMultiplaneOverlayComposition(settings_copy.BufferSettings.Format))
				{
					hardware_overlay_support = false;
					break;
				}
				else if (!hardware_overlay_support)
				{
					hardware_overlay_support = true;
				}
			}
		}

		if (!hardware_overlay_support)
		{
			LOG_WARN(DXGIConstants::DXGI_LOGGER, "Tried to create an OVERLAY swapchain without hardware Multi-Plane Overlay (MPO) acceleration. It will be slower.")
		}
	}

	if (factory_2)
	{
		DXGI_SWAP_CHAIN_DESC1 desc1{ Earendil::D3D12GAL::SwapChainCreationSettingsToDXGI1(settings_copy) };
		// DXGI_SWAP_CHAIN_FLAG_FOREGROUND_LAYER shouldn't be used, even for overlay, as it is only used by CoreWindow (UWP).
		// For DirectComposition and win32, this shouldn't be set.
		DXGI_SWAP_CHAIN_FULLSCREEN_DESC fullscreen_desc{ Earendil::D3D12GAL::SwapChainCreationSettingsToDXGI_SWAP_CHAIN_FULLSCREEN_DESC(settings_copy) };

		std::shared_ptr<DXGIOutputDevice> restricted_output{ std::dynamic_pointer_cast<DXGIOutputDevice>(settings_copy.RestrictedOutput.lock()) };

		// This flag shouldn't be set, see above
		ASSERT_EQUAL(desc1.Flags & DXGI_SWAP_CHAIN_FLAG_FOREGROUND_LAYER, 0);

		// D3D11 and previous would take the ID3D12Device as the 1st parameter for CreateSwapChainXXX. For D3D12, it is the direct command queue.

		// If overlay swapchain is needed, create it to be compatible with DirectComposition
		if (HasFlag(settings_copy.CreationFlags, SwapChainCreationFlags::OVERLAY))
		{
			// See https://learn.microsoft.com/en-us/windows/uwp/gaming/multisampling--scaling--and-overlay-swap-chain
			// Don't use CreateSwapChainForCoreWindow as it is for CoreWindow (UWP) only, use DirectComposition

			// See : https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_2/nf-dxgi1_2-idxgifactory2-createswapchainforcomposition
			// DirectComposition only supports FLIP types
			ASSERT(Earendil::Graphics::SwapChainPresentTypeHelper::IsPresentTypeFlip(settings_copy.PresentType));
			// See windows documentation : https://learn.microsoft.com/fr-fr/windows/win32/api/dxgi1_2/nf-dxgi1_2-idxgifactory2-createswapchainforcomposition
			// A composition swapchain should use DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL (what about FLIP_DISCARD)
			// A composition swapchain should use DXGI_SCALING_STRETCH
			if (FAILED(factory_2->CreateSwapChainForComposition(D3D12Device->GetDirectQueue().GetD3D12CommandQueue().Get(), &desc1, restricted_output ? restricted_output->GetDXGIOutput().Get() : nullptr, swap_chain1.GetAddressOf())))
			{
				LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not create DXGI1.2 DirectComposition overlay swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
				return nullptr;
			}
		}
		else if (FAILED(factory_2->CreateSwapChainForHwnd(D3D12Device->GetDirectQueue().GetD3D12CommandQueue().Get(), static_cast<HWND>(Settings.Window), &desc1, &fullscreen_desc, restricted_output ? restricted_output->GetDXGIOutput().Get() : nullptr, swap_chain1.GetAddressOf())))
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not create DXGI1.2 swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return nullptr;
		}
	
		if (HasFlag(settings_copy.CreationFlags, SwapChainCreationFlags::WAIT_FOR_PRESENT))
		{
			// TODO : IDXGISwapChain2::SetMaximumFrameLatency and IDXGISwapChain2::GetFrameLatencyWaitableObject
			// IDXGISwapChain2::SetMaximumFrameLatency can only be called on a swap chain created with DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT,
			// which corresponds to SwapChainCreationFlags::WAIT_FOR_PRESENT
		}

		// MakeWindowAssociation allows DXGI to monitor the window's messages, and to stop monitoring the previous window's messages.
		// Using the "Flags" parameter, we can configure if we want to exclude certain events from being received :
		// - DXGI_MWA_NO_WINDOW_CHANGES : DXGI won't be aware of mode changes
		// - DXGI_MWA_NO_ALT_ENTER : DXGI won't respond to a ALT+ENTER sequence
		// - DXGI_MWA_NO_PRINT_SCREEN : DXGI won't respond to PRINT SCREEN key
		// This is useful for applications that don't want the default DXGI behavior when going into fullscreen, and prefer to handle it themselves.


		// TODO : move to swapchain wrapper constructor
		if (FAILED(Factory->MakeWindowAssociation(static_cast<::HWND>(Settings.Window), 0)))
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not associate DXGI factory with window : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}

		return std::make_shared<DXGISwapChain>(swap_chain1, settings_copy);
	}
#else
	
	// If execution reaches this point, either DXGI1.2 isn't available or getting the IDXGIFactory2 failed, an overlay swapchain can't be created
	if (HasFlag(settings_copy.CreationFlags, SwapChainCreationFlags::OVERLAY))
	{
		LOG_WARN(::D3D12GAL::D3D12GAL_LOGGER, "Swapchain was requested for OVERLAY but it isn't supported.");
		// Remove the flag
		settings_copy.CreationFlags &= ~std::to_underlying(SwapChainCreationFlags::OVERLAY);
	}

#endif
	// Fallback method if DXGI1.2+ is not available or if any of the methods above failed

	ASSERT_EQUAL(HasFlag(settings_copy.CreationFlags, SwapChainCreationFlags::OVERLAY), false);

	if (!settings_copy.RestrictedOutput.expired())
	{
		LOG_WARN(::D3D12GAL::D3D12GAL_LOGGER, "Fallback to DXGI1.0 CreateSwapChain. The provided output ({}) to restrict content to could not be used.", Settings.RestrictedOutput.lock()->GetName());
	}

	// Since D3D 11.3 DXGIFactory::CreateSwapChain is not recommended anymore
	Microsoft::WRL::ComPtr<IDXGISwapChain> swap_chain{ nullptr };
	DXGI_SWAP_CHAIN_DESC desc{ Earendil::D3D12GAL::SwapChainCreationSettingsToDXGI(settings_copy, Settings.Window) };	

	// D3D11 and previous would take the ID3D12Device as the 1st parameter. For D3D12, it is the direct command queue.
	if (FAILED(Factory->CreateSwapChain(D3D12Device->GetDirectQueue().GetD3D12CommandQueue().Get(), &desc, swap_chain.GetAddressOf())))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not create DXGI1.0 swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return nullptr;
	}

	// TODO : move to swapchain wrapper constructor
	if (FAILED(Factory->MakeWindowAssociation(static_cast<::HWND>(Settings.Window), 0)))
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not associate DXGI factory with window : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}

	return std::make_shared<DXGISwapChain>(swap_chain, settings_copy);
}

bool Earendil::D3D12GAL::D3D12GALService::IsDebugEnabled() const
{
	// TODO : check debug actually enabled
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

	// You have to pass in the desired SDK version and provide a redistributable search path, relative to the main executable.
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
	// If the redist SDK version doesn't support it, this call returns D3D12_ERROR_INVALID_REDIST.
	HRESULT hr{ DeviceFactory->InitializeFromGlobalState() };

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
	// This is mostly to handle what to do if another device has already been created and the driver doesn't support independent devices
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

		// It must be called before the D3D12 device is created, otherwise the D3D12 device will be removed
		ASSERT_EQUAL(D3D12Device, nullptr);

		// In priority, if the DeviceFactory is valid, get ID3D12Debug through it, otherwise fallback to D3D12GetDebugInterface

		// CLSID_D3D12Debug is defined in d3d12.h
		if (DeviceFactory && FAILED(DeviceFactory->GetConfigurationInterface(CLSID_D3D12Debug, IID_PPV_ARGS(debug_controller.GetAddressOf()))))
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get 'ID3D12Debug' Debug Interface through the device factory : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
		else if (FAILED(D3D12GetDebugInterface(IID_PPV_ARGS(debug_controller.GetAddressOf()))))
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get 'ID3D12Debug' Debug Interface through D3D12GetDebugInterface : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}

		// If ID3D12Debug found, call EnableDebugLayer and try to get ID3D12Debug5 or ID3D12Debug1
		if (debug_controller)
		{
			debug_controller->EnableDebugLayer();

			ComPtr<ID3D12Debug1> debug_controller_1{ nullptr };

#ifdef __ID3D12Debug5_INTERFACE_DEFINED__
			ComPtr<ID3D12Debug5> debug_controller_5{ nullptr };
			if (SUCCEEDED(debug_controller->QueryInterface(IID_PPV_ARGS(debug_controller_5.GetAddressOf()))))
			{
				// Documentation : https://learn.microsoft.com/en-us/windows/win32/direct3d12/using-d3d12-debug-layer-gpu-based-validation
				debug_controller_5->SetEnableGPUBasedValidation(true);
				// https://www.tenforums.com/windows-10-news/166480-d3d12-debug-object-auto-naming-option-now-available.html
				// Windows 10 20236+
				debug_controller_5->SetEnableAutoName(true);
			}
			// If ID3D12Debug5 is not available, silently fail and try to get ID3D12Debug1
			else
#endif // __ID3D12Debug5_INTERFACE_DEFINED__
			
			if (SUCCEEDED(debug_controller->QueryInterface(IID_PPV_ARGS(debug_controller_1.GetAddressOf()))))
			{
				// Documentation : https://learn.microsoft.com/en-us/windows/win32/direct3d12/using-d3d12-debug-layer-gpu-based-validation
				debug_controller_1->SetEnableGPUBasedValidation(true);
			}
			else
			{
				LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get 'ID3D12Debug1' Debug Interface (from 'ID3D12Debug') : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			}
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

#if DXGI_MAX_VERSION >= 2
		// RegisterOcclusionStatusWindow 
		ComPtr<IDXGIFactory2> factory_2{ nullptr };
		if (SUCCEEDED(Factory->QueryInterface(IID_PPV_ARGS(factory_2.GetAddressOf()))))
		{
			ASSERT_EQUAL(WindowOcclusionEvent, INVALID_HANDLE_VALUE);
			// CreateEvent returns NULL on failure
			WindowOcclusionEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
			if (WindowOcclusionEvent == NULL)
			{
				LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not create win32 Event for 'WindowOcclusionEvent' : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			}
			else if (FAILED(factory_2->RegisterOcclusionStatusEvent(WindowOcclusionEvent, &WindowOcclusionEventToken)))
			{
				std::ignore = CloseHandle(WindowOcclusionEvent);
				WindowOcclusionEvent = INVALID_HANDLE_VALUE;
				LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not register 'WindowOcclusionEvent' on IDXGIFactory2 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			}
		}
		else
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get IDXGIFactory2 in order to create event for RegisterOcclusionStatusWindow : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
#endif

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
					std::ignore = CloseHandle(AdaptersChangedEvent);
					AdaptersChangedEvent = INVALID_HANDLE_VALUE;
					LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not register 'AdaptersChangedEvent' on IDXGIFactory7 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
				}
			}
		}
#endif

		// Check for tearing support, required by VRR displays
#if DXGI_MAX_VERSION >= 5
		ComPtr<IDXGIFactory5> factory_5{ nullptr };
		if (SUCCEEDED(Factory->QueryInterface(IID_PPV_ARGS(factory_5.GetAddressOf()))))
		{
			::BOOL supports_tearing{ false };
			if (FAILED(factory_5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &supports_tearing, sizeof(supports_tearing))))
			{
				LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not check for tearing support on IDXGIFactory5 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
				DXGISupportsTearing = false;
			}
			else
			{
				DXGISupportsTearing = supports_tearing;
			}
		}
		else
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get IDXGIFactory5 in order to query for tearing support : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			DXGISupportsTearing = false;
		}
#else
		LOG_WARN(::D3D12GAL::D3D12GAL_LOGGER, "Could not check for tearing support on this platform, defaulting to false.");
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
		// Using the DXGI_GPU_PREFERENCE we can sort the results by preference. This doesn't 
		// filter out adapters however.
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

#if DXGI_MAX_VERSION >= 3
	// DXGIGetDebugInterface1 comes from dxgi1_3.h.
	// DXGIGetDebugInterface comes from the dxgidebug dll (and dxgidebug.h header), which you need to access using LoadPackagedLibrary and GetModuleHandle.
	// Since this is not allowed for windows store apps, DXGIGetDebugInterface1 was added for DXGI.
	ComPtr<IDXGIInfoQueue> dxgi_info_queue{ nullptr };

	// Can be used to get any of the following interfaces : IDXGIDebug, IDXGIDebug1, and IDXGIInfoQueue
	// The first parameter ("Flags") is unused.
	if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(dxgi_info_queue.GetAddressOf()))))
	{
		DXGI_INFO_QUEUE_MESSAGE* message{ nullptr };
		SIZE_T message_size{ 0 };

		const UINT64 num_messages{ dxgi_info_queue->GetNumStoredMessagesAllowedByRetrievalFilters(DXGI_DEBUG_ALL) };
		for (UINT64 message_index{ 0 }; message_index < num_messages; ++message_index)
		{
			SIZE_T new_message_size{ 0 };

			// Obtain the size first
			if (FAILED(dxgi_info_queue->GetMessage(DXGI_DEBUG_ALL, message_index, nullptr, &new_message_size)))
			{
				LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "IDXGIInfoQueue::GetMessage failed to get message size (index {}) : '{}'.", message_index, Earendil::Windows::GetLastErrorCodeString());
			}

			if (new_message_size > message_size || !message)
			{
				std::free(message);
				message = nullptr;
				message_size = 0;

				message = static_cast<DXGI_INFO_QUEUE_MESSAGE*>(std::malloc(new_message_size));
				message_size = new_message_size;
			}

			// Then get the message's content
			if (SUCCEEDED(dxgi_info_queue->GetMessage(DXGI_DEBUG_ALL, message_index, message, &new_message_size)))
			{
				ASSERT_N_EQUAL(message, nullptr);
				switch (message->Severity)
				{
				case DXGI_INFO_QUEUE_MESSAGE_SEVERITY_CORRUPTION:
				case DXGI_INFO_QUEUE_MESSAGE_SEVERITY_ERROR:
					LOG_ERROR(DXGIConstants::DXGI_LOGGER, "[DXGI DEBUG MESSAGE {}] {}", message_index, message->pDescription);
					break;
				case DXGI_INFO_QUEUE_MESSAGE_SEVERITY_WARNING:
					LOG_WARN(DXGIConstants::DXGI_LOGGER, "[DXGI DEBUG MESSAGE {}] {}", message_index, message->pDescription);
					break;
				case DXGI_INFO_QUEUE_MESSAGE_SEVERITY_INFO:
				case DXGI_INFO_QUEUE_MESSAGE_SEVERITY_MESSAGE:
				default:
					LOG_INFO(DXGIConstants::DXGI_LOGGER, "[DXGI DEBUG MESSAGE {}] {}", message_index, message->pDescription);
					break;
				}
			}
			else
			{
				LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "IDXGIInfoQueue::GetMessage failed to get message content (index {}) : '{}'.", message_index, Earendil::Windows::GetLastErrorCodeString());
			}
			ASSERT_EQUAL(new_message_size, message_size);
		}

		if (message)
		{
			std::free(message);
			message = nullptr;
			message_size = 0;
		}

		dxgi_info_queue->ClearStoredMessages(DXGI_DEBUG_ALL);
	}
	else
	{
		LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Could not get DXGI Debug Info Queue Interface : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}
#endif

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
		// TODO : solve debug interface E_NOINTERFACE
		// D3D12Device->LogDebugStoredMessages();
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
		// Unregister DXGI 1.2 window occlusion event
#if DXGI_MAX_VERSION >= 2
		ComPtr<IDXGIFactory2> factory_2{ nullptr };
		if (WindowOcclusionEventToken != 0 && WindowOcclusionEvent != INVALID_HANDLE_VALUE && SUCCEEDED(Factory->QueryInterface(IID_PPV_ARGS(factory_2.GetAddressOf()))))
		{
			// This method doesn't have error handling
			factory_2->UnregisterOcclusionStatus(WindowOcclusionEventToken);
			WindowOcclusionEventToken = 0;
			if (!CloseHandle(WindowOcclusionEvent))
			{
				LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Close 'WindowOcclusionEvent' handle when deinitializing DXGI factory : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			}
			WindowOcclusionEvent = INVALID_HANDLE_VALUE;
		}
#endif

		// Unregister DXGI 1.6 adapters changed event
#if DXGI_MAX_VERSION >= 6
		ComPtr<IDXGIFactory7> factory_7{ nullptr };
		if (AdaptersChangedEventToken != 0 && AdaptersChangedEvent != INVALID_HANDLE_VALUE && SUCCEEDED(Factory->QueryInterface(IID_PPV_ARGS(factory_7.GetAddressOf()))))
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

#if DXGI_MAX_VERSION >= 2
	// If the Factory is nullptr, then the event token and event handle should have been correctly reset too
	ASSERT_EQUAL(WindowOcclusionEventToken, 0);
	ASSERT_EQUAL(WindowOcclusionEvent, INVALID_HANDLE_VALUE);
#endif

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
		const DWORD event_result{ WaitForSingleObject(AdaptersChangedEvent, 0) };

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

bool Earendil::D3D12GAL::D3D12GALService::QueryWindowOcclusionChanged()
{
	ASSERT_N_EQUAL(Factory, nullptr);

#if DXGI_MAX_VERSION >= 2
	if (WindowOcclusionEvent != INVALID_HANDLE_VALUE)
	{
		// Here, dwMilliseconds 0, it doesn't wait (and doesn't block the thread, this is immediate polling)
		const DWORD event_result{ WaitForSingleObject(WindowOcclusionEvent, 0) };

		// If event was signaled
		if (event_result == WAIT_OBJECT_0)
		{
			// TODO : check if in a multithreaded scenario, some listeners miss the even, and set the event to manual reset in CreateEvent and call reset here manually, using ResetEvent(WindowOcclusionEvent);
			return true;
		}
		else
		{
			return false;
		}
	}
#endif

	return false;
}

bool Earendil::D3D12GAL::D3D12GALService::SupportsVariableRefreshRateTearingDisplay() const
{
	// This shouldn't be called while the factory isn't created yet
	ASSERT_N_EQUAL(Factory, nullptr);
	return DXGISupportsTearing;
}

Microsoft::WRL::ComPtr<ID3D12Device> Earendil::D3D12GAL::D3D12GALService::GetD3D12LogicalDevice() const
{
	// This shouldn't be called while the factory isn't created yet
	ASSERT_N_EQUAL(Factory, nullptr);
	if (D3D12Device)
	{
		return D3D12Device->GetD3D12Device();
	}
	return nullptr;
}

Microsoft::WRL::ComPtr<IDXGIFactory1> Earendil::D3D12GAL::D3D12GALService::GetDXGIFactory() const
{
	return Factory;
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

		auto supports_value = [&get_format_support](ResourceFormatValueFlags Flag, DXGI_FORMAT Format) -> std::pair<ResourceFormatValueFlags, std::pair<ResourceFormatUsageFlags, DXGI_FORMAT>>
		{
			return std::make_pair(Flag, std::make_pair(get_format_support(Format), Format));
		};

#define D3D12GAL_DEFINE_SUPPORT(EnumValue, BytesPerBlock, BlockX, BlockY, BlockZ, ...) SetFormatSupport((EnumValue), Earendil::Graphics::ResourceFormatInfo::SupportInfo{ (BytesPerBlock), (BlockX), (BlockY), (BlockZ), { __VA_ARGS__ } })

	D3D12GAL_DEFINE_SUPPORT(ResourceFormatLayout::R8, 1, 1, 1, 1, supports_value(ResourceFormatValueFlags::TYPELESS, DXGI_FORMAT_R8_TYPELESS), supports_value(ResourceFormatValueFlags::UNORM, DXGI_FORMAT_R8_UNORM), supports_value(ResourceFormatValueFlags::SNORM, DXGI_FORMAT_R8_SNORM), supports_value(ResourceFormatValueFlags::SINT, DXGI_FORMAT_R8_SINT), supports_value(ResourceFormatValueFlags::UINT, DXGI_FORMAT_R8_UINT));
	D3D12GAL_DEFINE_SUPPORT(ResourceFormatLayout::R32G32B32A32, 16, 1, 1, 1, supports_value(ResourceFormatValueFlags::TYPELESS, DXGI_FORMAT_R32G32B32A32_TYPELESS), supports_value(ResourceFormatValueFlags::FLOAT, DXGI_FORMAT_R32G32B32A32_FLOAT), supports_value(ResourceFormatValueFlags::SINT, DXGI_FORMAT_R32G32B32A32_SINT), supports_value(ResourceFormatValueFlags::UINT, DXGI_FORMAT_R32G32B32A32_UINT));
	D3D12GAL_DEFINE_SUPPORT(ResourceFormatLayout::R16G16B16A16, 8, 1, 1, 1, supports_value(ResourceFormatValueFlags::TYPELESS, DXGI_FORMAT_R16G16B16A16_TYPELESS), supports_value(ResourceFormatValueFlags::FLOAT, DXGI_FORMAT_R16G16B16A16_FLOAT), supports_value(ResourceFormatValueFlags::UINT, DXGI_FORMAT_R16G16B16A16_UINT), supports_value(ResourceFormatValueFlags::SINT, DXGI_FORMAT_R16G16B16A16_SINT), supports_value(ResourceFormatValueFlags::UNORM, DXGI_FORMAT_R16G16B16A16_UNORM), supports_value(ResourceFormatValueFlags::SNORM, DXGI_FORMAT_R16G16B16A16_SNORM));
	D3D12GAL_DEFINE_SUPPORT(ResourceFormatLayout::R8G8B8A8, 4, 1, 1, 1, supports_value(ResourceFormatValueFlags::TYPELESS, DXGI_FORMAT_R8G8B8A8_TYPELESS), supports_value(ResourceFormatValueFlags::UINT, DXGI_FORMAT_R8G8B8A8_UINT), supports_value(ResourceFormatValueFlags::SINT, DXGI_FORMAT_R8G8B8A8_SINT), supports_value(ResourceFormatValueFlags::UNORM, DXGI_FORMAT_R8G8B8A8_UNORM), supports_value(ResourceFormatValueFlags::SNORM, DXGI_FORMAT_R8G8B8A8_SNORM), supports_value(ResourceFormatValueFlags::SRGB, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB));

#undef D3D12GAL_DEFINE_SUPPORT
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
		LogDREDOutput();
		LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "Graphics device changed, re-creating DXGI Factory and state.");
		// If any older Factory is still present, and/or registered events, release/close them first.
		// The factory is then re-created (first calling DeinitializeDXGIFactory), and the new adapters are enumerated.
		// All the previous adapters (including PreferredAdapter) are freed.
		InitializeD3DState();
	}

	if (QueryWindowOcclusionChanged())
	{
		LOG_INFO(::D3D12GAL::D3D12GAL_LOGGER, "Window occlusion changed (occlusion/minimization/maximization/monitor connect).");

		for (std::shared_ptr<DXGIGraphicsDevice> adapter : Adapters)
		{
			adapter->InitializeOutputDevices();
		}

		if (SoftwareAdapter)
		{
			SoftwareAdapter->InitializeOutputDevices();
		}
	}
}