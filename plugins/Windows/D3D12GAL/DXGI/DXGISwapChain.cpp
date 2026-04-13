#include "DXGISwapChain.h"

#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT, ASSERT_EQUAL
#include <common/Utils_Windows.h> // WCharStrToString, GetWindow
#include <common/Logger.h> // LOG_DEBUG, LOG_ERROR_BREAK, LOG_WARN
#include <graphics/IGraphicsOutputDevice.h> // IGraphicsOutputDevice
#include "DXGIConstants.h" // Earendil::D3D12GAL::DXGIConstants namespace
#include "DXGIOutputDevice.h" // DXGIOutputDevice
#include "DXGIUtils.h" // MonitorRotationToDXGI_MODE_ROTATION, DXGI_MODE_ROTATIONToMonitorRotation
#include "../D3D12GALService.h" // D3D12GALService
#include "../D3D12GraphicsLogicalDevice.h" // D3D12GraphicsLogicalDevice

#include <handleapi.h> // CloseHandle
#include <synchapi.h> // WaitForSingleObjectEx
// Also link against dwmapi.lib
#include <dwmapi.h> // DwmIsCompositionEnabled

#include <memory> // std::dynamic_pointer_cast

using Microsoft::WRL::ComPtr;
using namespace Earendil::D3D12GAL;
using namespace Earendil::Graphics;
using namespace Earendil::Service;

// IDXGISwapChain4 (dxgi1_5.h) adds SetHDRMetaData, which is deprecated because the metadata may be ignored, see recommended HDR https://learn.microsoft.com/en-us/windows/win32/direct3darticles/high-dynamic-range

// For fullscreen handling, see : https://learn.microsoft.com/en-us/windows/win32/direct3darticles/dxgi-best-practices#full-screen-issues
// For explanations on Full Screen Exclusive and optimizations : https://devblogs.microsoft.com/directx/demystifying-full-screen-optimizations/

/*
Resizing a DXGI swapchain and setting fullscreen state.

Use IDXGISwapChain::ResizeBuffers to change the backbuffer's resolution/format/count (e.g. double -> triple buffering) and fully reallocate it.
-> In windowed mode, when the window is resized (WM_SIZE)
-> When entering fullscreen state, to set the backbuffer's resolution to match exactly the output resolution
-> Any pointer to the buffers of the previous backbuffer should be invalidated first !
-> Release all resources that reference the backbuffer and unbind the render targets from the pipeline before calling ResizeBuffers
-> MSAA sample count is set at creation time, it can not be changed afterwards, although it is among the parameters struct of ResizeBuffers
// TODO : check this

-> Pass 0 for Width and Height to keep current resolution (useful if only changing format/count), except for overlay swapchain (provide actual wanted resolution)
// TODO : create helper methods that leverage this (ChangeFormat, SetBackbufferCount)

Use IDXGISwapChain::ResizeTarget to change the display and output mode of the monitor, without resizing the buffers.
-> This is only useful in fullscreen state to change the display mode (e.g. the refresh rate 60Hz -> 120Hz or set a specific resolution).
-> If used in windowed mode (uselss usually), will actually resize the window's borders, instead of having to call a win32 API (SetWindowPos). The display mode has no effect.
-> Shouldn't be used with a swapchain created with CreateSwapChainForComposition (overlay swap chain)
-> It is a good practice to call ResizeBuffers afterwards
-> The requested mode must be supported, especially for the refresh rate, first check with IDXGIOutput::GetDisplayModeList or IDXGIOutput::FindClosestMatchingMode


When calling IDXGISwapChain::SetFullscreenState :
-> In fullscreen exclusive, the most optimized path is using a FLIP present type, if front and back buffer match in resolution and format, otherwise it fallsback to a BITBLT (bit-block transfer).
-> DXGI sends a WM_SIZE message to the application, which normally it should already listen to and call ResizeBuffers
-> If setting fullscreen, by default, this sets the display and output mode automatically, so that the resolution matches the monitor
-> Call ResizeTarget FIRST to set a specific fullscreen mode. Then, calling IDXGISwapChain::SetFullccreenState will detect that a fullscreen mode has been set, and just use it.
-> The opposite (IDXGISwapChain::SetFullscreenState then IDXGISwapChain::ResizeTarget), this generates an extra WM_SIZE, and DXGI performs two mode changes (flickering)
-> You should call ResizeTarget again afterwards, but with RefreshRate set 0. This is usally a no-op ignored by DXGI but can help, in that case avoid issues.
   When RefreshRate is 0, this gets the actual highest supported RefreshRate of the monitor to ensure compatibility and avoid tearing if exact RefreshRate doesn't match.
-> IF YOU CAN, DON'T USE THIS (full screen exclusive), BUT RATHER BORDERLESS WINDOWED (which has the same effect thanks to fullscreen optimization, FSO)

Use DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH when creating the swapchain and presenting :
-> Allows the application to automatically switch modes with IDXGISwapChain::SetFullscreenState when in fullscreen mode
-> ResizeTarget can still be used either way to set a display output mode explicitely
-> With this flag set, IDXGISwapChain::SetFullscreenState, when setting fullscreen, will set the display output mode to best match the BACKBUFFER instead of the MONITOR
-> Avoid in modern FLIP swapchains, prefer a borderless window and use ResizeTarget


This leads to 3 strategies :
- WINDOWED
  When receiving WM_SIZE messages, call ResizeBuffers
- BORDERLESS WINDOWED FULLSCREEN (performant thanks to FSO)
  Use a FLIP present type.
  Make window class borderless and set to monitor resolution.
  Call ResizeBuffers once.
  The DWM compositor still runs.
- FULLSCREEN EXCLUSIVE (LEGACY)
  Don't use DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH
  Call ResizeTargets to change output display mode
  Call SetFullscreenState(TRUE, ...), which will just use the previously set mode instead of setting one automatically
  Call ResizeTargets afterwards with RefreshRate set to 0



*/

DXGISwapChain::DXGISwapChain(D3D12GraphicsLogicalDevice& Owner, const SwapChainCreationSettings& Settings) : SwapChain{ nullptr }, CurrentCreationSettings{ Settings }, Owner{ Owner }
{
	ASSERT_EQUAL(SwapChain, nullptr);

	// Intel recommends FLIP_SEQUENTIAL for Windows 8 and FLIP_DISCARD for Windows 10 and Windows 11
	// TODO : implement this as a strategy pattern

<<<<<<< HEAD
DXGISwapChain::DXGISwapChain(D3D12GraphicsLogicalDevice& Owner, const SwapChainCreationSettings& Settings)
{
	ASSERT(Settings.BufferSettings.IsValid());
	// The window handle must be valid whether we are using CreateSwapChainForHwnd or CreateSwapChain
	ASSERT_N_EQUAL(Settings.Window, nullptr);

	D3D12GALService *const gal{ D3D12GALService::GetInstance() };
	ASSERT_N_EQUAL(gal, nullptr);

	const ResourceFormatInfo& format_info{ gal->GetFormatInfo(Settings.BufferSettings.Format.FormatLayout) };
	ASSERT(format_info.IsSupported());

	// TODO : make utility functions in ResourceFormatInfo
	const ResourceFormatInfo::SupportInfo support_info{ format_info.GetSupportInfo().value() };
	auto resource_format_support{ support_info.PlatformAPIFormatPerValueType.find(Settings.BufferSettings.Format.ValueType) };
	ASSERT(resource_format_support != support_info.PlatformAPIFormatPerValueType.end());
	const ResourceFormatUsageFlags resource_usage_flags{ resource_format_support->second.first };
	ASSERT(HasFlag(resource_usage_flags, ResourceFormatUsageFlags::DISPLAYABLE));

	if (!SwapChainPresentTypeHelper::IsPresentTypeFlip(Settings.PresentType))
	{
		LOG_WARN(::DXGIConstants::DXGI_LOGGER, "Requested swap chain present type is a not a flip mode. This might be less performant.");
	}
	else
	{
		// If using FLIP mode, at least two buffers are needed
		ASSERT(Settings.BufferSettings.BufferCount >= 2);
	}

	if (Settings.ScreenState == ScreenMode::FULLSCREEN_EXCLUSIVE)
	{
		LOG_WARN(::DXGIConstants::DXGI_LOGGER, "Creating a fullscreen exclusive swapchain is not recommended (see https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgiswapchain-setfullscreenstate#remarks).");
	}

	// We need to create a mutable copy, so that some extra flags can be added/removed automatically
	SwapChainCreationSettings settings_copy{ Settings };

	// If any alpha mode other than SwapChainAlphaMode::IGNORE_ALPHA is set, check that the swapchain has the OVERLAY creation flag.
	// These flags are not allowed for HWND swapchains (only for DirectComposition or CoreWindow swapchain).
	if (settings_copy.Alpha.has_value() && settings_copy.Alpha.value() != SwapChainAlphaMode::IGNORE_ALPHA)
	{
		ASSERT(HasFlag(settings_copy.CreationFlags, SwapChainCreationFlags::OVERLAY));
	}

	// If tearing/VRR is requested but not supported
	if (HasFlag(settings_copy.CreationFlags, SwapChainCreationFlags::ALLOW_TEARING_IF_SUPPORTED))
	{
		if (!gal->SupportsVariableRefreshRateTearingDisplay())
		{
			LOG_ERROR_BREAK(::DXGIConstants::DXGI_LOGGER, "Requested tearing for swap chain creation but tearing is not supported on this graphics device : '{}'.", gal->GetUsedGraphicsDevice()->GetDeviceDescription());

			// Remove the flag
			settings_copy.CreationFlags &= ~std::to_underlying(SwapChainCreationFlags::ALLOW_TEARING_IF_SUPPORTED);
		}
	}

	std::shared_ptr<D3D12GraphicsLogicalDevice> d3d12_device{ std::dynamic_pointer_cast<D3D12GraphicsLogicalDevice>(gal->GetGraphicsLogicalDevice().lock()) };

	ASSERT_N_EQUAL(d3d12_device, nullptr);

#if DXGI_MAX_VERSION >= 2
	Microsoft::WRL::ComPtr<IDXGIFactory2> factory_2{ nullptr };
	Microsoft::WRL::ComPtr<IDXGISwapChain1> swap_chain1{ nullptr };

	if (FAILED(gal->GetDXGIFactory()->QueryInterface(IID_PPV_ARGS(factory_2.GetAddressOf()))))
	{
		LOG_ERROR_BREAK(::DXGIConstants::DXGI_LOGGER, "Could not get IDXGIFactory2 from IDXGIFactory1.");
	}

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
				LOG_ERROR_BREAK(::DXGIConstants::DXGI_LOGGER, "DwmIsCompositionEnabled failed. Assuming composition is not supported.");
			}
		}
		else
		{
			LOG_ERROR_BREAK(::DXGIConstants::DXGI_LOGGER, "DwmIsCompositionEnabled is not available on pre-Vista systems. Assuming composition is not supported.");
		}


		if (!dwm_composition_enabled)
		{
			LOG_ERROR_BREAK(::DXGIConstants::DXGI_LOGGER, "DWM doesn't support composition. Can not create OVERLAY swapchain.");
			return;
		}

		bool hardware_overlay_support{ false };

		const Earendil::Graphics::IGraphicsDevice& logical_device{ Owner.GetUnderlyingGraphicsDevice() };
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
			if (FAILED(factory_2->CreateSwapChainForComposition(d3d12_device->GetDirectQueue().GetD3D12CommandQueue().Get(), &desc1, restricted_output ? restricted_output->GetDXGIOutput().Get() : nullptr, swap_chain1.GetAddressOf())))
			{
				LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not create DXGI1.2 DirectComposition overlay swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
				return;
			}
		}
		else if (FAILED(factory_2->CreateSwapChainForHwnd(d3d12_device->GetDirectQueue().GetD3D12CommandQueue().Get(), static_cast<HWND>(Settings.Window), &desc1, &fullscreen_desc, restricted_output ? restricted_output->GetDXGIOutput().Get() : nullptr, swap_chain1.GetAddressOf())))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not create DXGI1.2 HWND swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return;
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


		if (FAILED(factory_2->MakeWindowAssociation(static_cast<::HWND>(Settings.Window), 0)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not associate DXGI factory with window : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}

		SwapChain = swap_chain1;
		CurrentCreationSettings = settings_copy;
		return;
	}

#else

	// If execution reaches this point, either DXGI1.2 isn't available or getting the IDXGIFactory2 failed, an overlay swapchain can't be created
	if (HasFlag(settings_copy.CreationFlags, SwapChainCreationFlags::OVERLAY))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Swapchain was requested for OVERLAY but it isn't supported.");
		// Remove the flag
		settings_copy.CreationFlags &= ~std::to_underlying(SwapChainCreationFlags::OVERLAY);
	}

#endif

	// Fallback method if DXGI1.2+ is not available or if any of the methods above failed

	ASSERT_EQUAL(HasFlag(settings_copy.CreationFlags, SwapChainCreationFlags::OVERLAY), false);

	if (!settings_copy.RestrictedOutput.expired())
	{
		LOG_WARN(DXGIConstants::DXGI_LOGGER, "Fallback to DXGI1.0 CreateSwapChain. The provided output ({}) to restrict content to could not be used.", Settings.RestrictedOutput.lock()->GetName());
	}

	// Since D3D 11.3 DXGIFactory::CreateSwapChain is not recommended anymore
	Microsoft::WRL::ComPtr<IDXGISwapChain> swap_chain{ nullptr };
	DXGI_SWAP_CHAIN_DESC desc{ Earendil::D3D12GAL::SwapChainCreationSettingsToDXGI(settings_copy, Settings.Window) };

	// D3D11 and previous would take the ID3D12Device as the 1st parameter. For D3D12, it is the direct command queue.
	if (FAILED(gal->GetDXGIFactory()->CreateSwapChain(d3d12_device->GetDirectQueue().GetD3D12CommandQueue().Get(), &desc, swap_chain.GetAddressOf())))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not create DXGI1.0 swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}

	if (FAILED(gal->GetDXGIFactory()->MakeWindowAssociation(static_cast<::HWND>(Settings.Window), 0)))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not associate DXGI factory with window : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}

	SwapChain = swap_chain;
	CurrentCreationSettings = settings_copy;
=======
	InitializeSwapChain(Settings);
>>>>>>> 2c479b8272486c6ac02276fe22ef64f094e8f5d2
}

DXGISwapChain::~DXGISwapChain()
{
	DeinitializeSwapChain();
}

void DXGISwapChain::SetFullScreenState(ScreenMode NewFullScreenMode, std::shared_ptr<IGraphicsOutputDevice> TargetDevice)
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

	if (!CanSwitchFullscreenWindowed())
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Tried to change the fullscreen state of a swapchain after creation that doesn't have the ALLOW_CHANGE_FULLSCREEN_STATE flag.");
		return;
	}

	const ::BOOL new_is_fullscreen{ NewFullScreenMode == Graphics::ScreenMode::FULLSCREEN || NewFullScreenMode == ScreenMode::FULLSCREEN_EXCLUSIVE };

	LOG_INFO(DXGIConstants::DXGI_LOGGER, "Changing fullscren state {} -> new state {}. Output target restricted : {}", fmt::underlying(CurrentCreationSettings.ScreenState), fmt::underlying(NewFullScreenMode), TargetDevice ? TargetDevice->GetName() : "<none>");

	// On D3D12 : ScreenMode::FULLSCREEN will be implemented as borderless windowed fullscreen instead of fullscreen exclusive (FSE)

	std::shared_ptr<DXGIOutputDevice> dxgi_output{ std::dynamic_pointer_cast<DXGIOutputDevice>(TargetDevice) };

	if (!new_is_fullscreen && TargetDevice)
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "When setting a swap chain to WINDOWED, there musn't be a target output as it is only useful for fullscreen.");
		return;
	}

	// Check IsCurrentlyActive() (corresponds to AttachedToDesktop) only if fullscreen is requested.
	// SetFullscreenState, which is called in fullscreen exclusive, would return DXGI_ERROR_NOT_CURRENTLY_AVAILABLE
	if (TargetDevice && !TargetDevice->IsCurrentlyActive() && NewFullScreenMode == ScreenMode::FULLSCREEN_EXCLUSIVE)
	{
		LOG_WARN(DXGIConstants::DXGI_LOGGER, "Tried to set swap chain to fullscreen exclusive on target output '{}' which is not active (DXGI : AttachedToDesktop is false).", TargetDevice->GetName());
		return;
	}

	ComPtr<IDXGIOutput> output{ nullptr };
	
	if (dxgi_output)
	{
		output = dxgi_output->GetDXGIOutput();
		if (!output)
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Swap chain target output '{}' is a DXGIOutputDevice that doesn't reference a valid IDXGIOutput.", TargetDevice->GetName());
		}
	}

	switch (NewFullScreenMode)
	{
	case Earendil::Graphics::ScreenMode::FULLSCREEN:
		SetScreenStateFullscreenWindowed();
		break;
	case Earendil::Graphics::ScreenMode::FULLSCREEN_EXCLUSIVE:
		SetScreenStateFullscreenExclusive();
		break;
	case Earendil::Graphics::ScreenMode::WINDOWED:
		SetScreenStateWindowed(250, 250);
		break;
	default:
		break;
	}

	// Old code
	/*if (NewFullScreenMode == ScreenMode::FULLSCREEN_EXCLUSIVE)
	{
		// If fullscreen, can optionally specify an output (or nullptr). For windowed, output must be nullptr.
		// This is already checked above and logs an error but doesn't prevent the execution, we handle this case manually and set to nullptr if not fullscreen.
		if (FAILED(SwapChain->SetFullscreenState(new_is_fullscreen, new_is_fullscreen ? output.Get() : nullptr)))
		{
			if (output)
			{
				LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Failed to set fullscreen exclusive state on swap chain for output '{}' : '{}'.", TargetDevice->GetName(), Earendil::Windows::GetLastErrorCodeString());
			}
			else
			{
				LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Failed to set fullscreen exclusive state on swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			}
		}
	}
	else if (new_is_fullscreen)
	{
		// ASSERT_N_EQUAL(GetFullScreenState(), ScreenMode::FULLSCREEN);
		// TODO : call ResizeTarget and ResizeBuffers
		// Will return DXGI_STATUS_MODE_CHANGE_IN_PROGRESS if a resize is already in progress
		// SwapChain->ResizeTarget();
		// TODO : ResizeBuffers();
	}*/
}

ScreenMode DXGISwapChain::GetFullScreenState() const
{
	// If we tried to use IDXGISwapChain::GetFullscreenState, that would only tell us whether the swapchain is fullscreen exclusive or not
	// Both windowed and borderless windowed fullscreen are recognized by DXGI as windowed (IDXGISwapChain::GetFullscreenState outputs false)

	// This is just for the assertion
	::BOOL fullscreen_exclusive{ false };
	if (FAILED(SwapChain->GetFullscreenState(&fullscreen_exclusive, nullptr)))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Failed to get fullscreen exclusive state on swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}
	else
	{
		ASSERT_EQUAL(fullscreen_exclusive, CurrentCreationSettings.ScreenState == ScreenMode::FULLSCREEN_EXCLUSIVE);
	}
	

	return CurrentCreationSettings.ScreenState;
}

IGraphicsOutputDevice* DXGISwapChain::GetCurrentMajorOutputDevice() const
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

	// IDXGISwapChain::GetContainingOutput can't be used with composition (overlay) swapchains or UWP CoreWindow swap chains (unsupported)
	// See : https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgiswapchain-getcontainingoutput

	if (HasFlag(CurrentCreationSettings.CreationFlags, SwapChainCreationFlags::OVERLAY))
	{
		LOG_WARN(DXGIConstants::DXGI_LOGGER, "Tried to get major output device on an overlay swapchain created for composition. Returned value is nullptr.")
		return nullptr;
	}

	::ComPtr<IDXGIOutput> major_output{ nullptr };
	if (FAILED(SwapChain->GetContainingOutput(major_output.GetAddressOf())))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Failed to get containing major output on swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return nullptr;
	}

	D3D12GALService *const instance{ D3D12GALService::GetInstance() };
	ASSERT_N_EQUAL(instance, nullptr);
	std::shared_ptr<IGraphicsDevice> graphics_device{ instance->GetUsedGraphicsDevice() };
	ASSERT_N_EQUAL(graphics_device, nullptr);

	std::shared_ptr<IGraphicsOutputDevice> matching_output_device{ nullptr };

	for (std::size_t i{ 0 }; i < graphics_device->GetGraphicsOutputDevicesCount(); ++i)
	{
		std::shared_ptr<IGraphicsOutputDevice> output_device{ graphics_device->GetGraphicsOutputDeviceByIndex(i) };
		ASSERT_N_EQUAL(output_device, nullptr);
		std::shared_ptr<DXGIOutputDevice> dxgi_output{ std::dynamic_pointer_cast<DXGIOutputDevice>(output_device) };
		ASSERT_N_EQUAL(dxgi_output, nullptr);

		if (dxgi_output->GetDXGIOutput() == major_output)
		{
			matching_output_device = output_device;
			break;
		}
	}

	if (!CurrentCreationSettings.RestrictedOutput.expired())
	{
		ASSERT_EQUAL(CurrentCreationSettings.RestrictedOutput.lock(), matching_output_device);
	}

	if (!matching_output_device)
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Couldn't get IGraphicsOutputDevice on device '{}' that corresponds to the IDXGIOutput value of the major output.", graphics_device->GetDeviceDescription());
		return nullptr;
	}

	return matching_output_device.get();
}

IGraphicsOutputDevice* DXGISwapChain::GetCurrentRestrictedOutput() const
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

	std::shared_ptr<IGraphicsOutputDevice> restricted_output{ CurrentCreationSettings.RestrictedOutput.lock() };

#if DXGI_MAX_VERSION >= 2

	{
		// Assert that restricted output queried from swapchain matches the creation settings
		::ComPtr<IDXGIOutput> actual_restricted_output{ GetDXGIRestrictedOutput() };

		ASSERT_EQUAL(actual_restricted_output.Get(), GetDXGIRestrictedOutputFromCreationSettings().Get());
	}

#endif

	return restricted_output.get();
}

void DXGISwapChain::Present()
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

#if DXGI_MAX_VERSION >= 2
	::ComPtr<IDXGISwapChain1> swapchain_1{ nullptr };
	if (SUCCEEDED(SwapChain->QueryInterface(IID_PPV_ARGS(swapchain_1.GetAddressOf()))))
	{
		// TODO : set DXGI_PRESENT_RESTRICT_TO_OUTPUT if restricted output provided
		// TODO : set DXGI_PRESENT_ALLOW_TEARING if needed (DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING flag set on swapchain)
		// DXGI_PRESENT_ALLOW_TEARING  can only be used with sync interval 0
		const UINT present_flags{ 0 };
		DXGI_PRESENT_PARAMETERS dirty_rects
		{
			.DirtyRectsCount = 0,
			.pDirtyRects = nullptr,
			.pScrollRect = nullptr,
			.pScrollOffset = nullptr,
		};
		// TODO : log error
		// TODO : use sync interval 0 if tearing is allowed
		swapchain_1->Present1(1, present_flags, &dirty_rects);
	}
#endif

	// TODO : fallback to Present

	// TODO : https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/variable-refresh-rate-displays

	CurrentBackBufferIndex = -1;
	// TODO : only increment if present succeeded
	PresentCount++;
}

std::size_t DXGISwapChain::GetPresentCount() const
{
	UINT present_count{ 0 };
	if (FAILED(SwapChain->GetLastPresentCount(&present_count)))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Failed to get present count on swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return 0;
	}
	return static_cast<std::size_t>(present_count);
}

bool DXGISwapChain::IsRotationSupported() const
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

	// Rotation isn't supported in fullscreen exclusive
	if (GetFullScreenState() == ScreenMode::FULLSCREEN_EXCLUSIVE)
	{
		return false;
	}

#if DXGI_MAX_VERSION >= 2
	// Bitblt present types don't support monitor rotation, a call to IDXGISwapChain1::SetMonitorRotation would return DXGI_ERROR_INVALID_CALL
	if (SwapChainPresentTypeHelper::IsPresentTypeFlip(CurrentCreationSettings.PresentType))
	{
		return true;
	}
#endif

	return false;
}

void DXGISwapChain::SetRotation(MonitorRotation NewRotation)
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

	// See : https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_2/nf-dxgi1_2-idxgiswapchain1-setrotation
	
	if (!IsRotationSupported())
	{
		LOG_WARN(DXGIConstants::DXGI_LOGGER, "BITBLT swapchain doesn't support rotation.");
		return;
	}

#if DXGI_MAX_VERSION >= 2

	::ComPtr<IDXGISwapChain1> swapchain_1{ nullptr };
	if (FAILED(SwapChain->QueryInterface(IID_PPV_ARGS(swapchain_1.GetAddressOf()))))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get IDXGISwapChain1 from IDXGISwapChain to set rotation : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}

	if (FAILED(swapchain_1->SetRotation(MonitorRotationToDXGI_MODE_ROTATION(NewRotation))))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not set swapchain rotation : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}

#endif
}

MonitorRotation DXGISwapChain::GetRotation()
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

	// See : https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_2/nf-dxgi1_2-idxgiswapchain1-setrotation

	if (!IsRotationSupported())
	{
		LOG_WARN(DXGIConstants::DXGI_LOGGER, "BITBLT swapchain doesn't support rotation.");
		return MonitorRotation::ROTATION_IDENTITY;
	}

#if DXGI_MAX_VERSION >= 2

	::ComPtr<IDXGISwapChain1> swapchain_1{ nullptr };
	if (FAILED(SwapChain->QueryInterface(IID_PPV_ARGS(swapchain_1.GetAddressOf()))))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get IDXGISwapChain1 from IDXGISwapChain to get rotation : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return MonitorRotation::ROTATION_IDENTITY;
	}

	DXGI_MODE_ROTATION rotation{ DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_IDENTITY };
	if (FAILED(swapchain_1->GetRotation(&rotation)))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get swapchain rotation : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return MonitorRotation::ROTATION_IDENTITY;
	}

	return DXGI_MODE_ROTATIONToMonitorRotation(rotation);

#endif

	return MonitorRotation::ROTATION_IDENTITY;
}

std::size_t DXGISwapChain::GetBackbufferIndex() const
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

	// Return member backbuffer index, assert that equals IDXGISwapChain3::GetCurrentBackBufferIndex
#if DXGI_MAX_VERSION >= 4
	::ComPtr<IDXGISwapChain3> swap_chain_3{ nullptr };
	if (SUCCEEDED(SwapChain->QueryInterface(IID_PPV_ARGS(swap_chain_3.GetAddressOf()))))
	{
		const UINT backbuffer_index{ swap_chain_3->GetCurrentBackBufferIndex() };
		ASSERT(backbuffer_index >= 0);
		ASSERT(backbuffer_index < CurrentCreationSettings.BufferSettings.BufferCount);
		ASSERT_EQUAL(backbuffer_index, CurrentBackBufferIndex);

		return backbuffer_index;
	}
#endif
	// Return cached backbuffer index
	return CurrentBackBufferIndex;
}

WindowHandle DXGISwapChain::GetAssociatedWindow() const
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

#if DXGI_MAX_VERSION >= 2
	::ComPtr<IDXGISwapChain1> swap_chain_1{ nullptr };
	if (FAILED(SwapChain->QueryInterface(IID_PPV_ARGS(swap_chain_1.GetAddressOf()))))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get IDXGISwapChain1 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return nullptr;
	}

	// IDXGISwapChain1::GetHwnd fails with DXGI_ERROR_INVALID_CALL if the swapchain isn't based on a HWND
	// This is the case for UWP CoreWindow swapchains (not supported) or composition swapchains.
	if (HasFlag(CurrentCreationSettings.CreationFlags, SwapChainCreationFlags::OVERLAY))
	{
		LOG_WARN(DXGIConstants::DXGI_LOGGER, "Tried to get associated window on an overlay swapchain created for composition. Returned value is nullptr.")
		return nullptr;
	}

	::HWND associated_hwnd{ nullptr };
	if (FAILED(swap_chain_1->GetHwnd(&associated_hwnd)))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get swapchain's associated window : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return nullptr;
	}

	ASSERT_EQUAL(associated_hwnd, static_cast<::HWND>(CurrentCreationSettings.Window));
	return associated_hwnd;
#endif

	return CurrentCreationSettings.Window;
}

void DXGISwapChain::ResizeSwapChain(const SwapChainBufferSettings& NewSettings)
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

	// See this doc : https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/d3d10-graphics-programming-guide-dxgi#handling-window-resizing
	// See this doc : https://learn.microsoft.com/en-us/windows/win32/api/DXGI/nf-dxgi-idxgiswapchain-resizebuffers

	
	const std::size_t current_buffer_count{ GetBufferCount() };
	const bool change_buffer_count{ NewSettings.BufferCount > 0 && NewSettings.BufferCount != current_buffer_count };
	const bool change_format{ NewSettings.Format.IsValid() && NewSettings.Format != GetBufferFormat() };
	// A default value of 0 preserves the buffer count
	std::size_t new_buffer_count{ 0 };
	DXGI_FORMAT new_format{ DXGI_FORMAT_UNKNOWN };

	if (change_buffer_count)
	{
		if (SwapChainPresentTypeHelper::IsPresentTypeFlip(CurrentCreationSettings.PresentType))
		{
			// If using FLIP mode, at least two buffers are needed
			ASSERT(NewSettings.BufferCount >= 2);
		}

		const std::size_t max_buffer_count{ D3D12GAL::D3D12GALService::GetInstance()->GetMaximumSupportedSwapchainBackBuffers() };

		if (NewSettings.BufferCount >= max_buffer_count)
		{
			LOG_WARN(DXGIConstants::DXGI_LOGGER, "Tried to create a swapchain with {} total buffers (front + back), the limit is {}.", NewSettings.BufferCount, max_buffer_count);
			new_buffer_count = max_buffer_count;
		}
		else
		{
			new_buffer_count = NewSettings.BufferCount;
		}

		LOG_INFO(DXGIConstants::DXGI_LOGGER, "Changing swapchain buffer count from {} to {}.", current_buffer_count, NewSettings.BufferCount);
	}

	if (change_format)
	{
		D3D12GALService *const gal{ D3D12GALService::GetInstance() };
		ASSERT_N_EQUAL(gal, nullptr);
		const ResourceFormatInfo& format_info{ gal->GetFormatInfo(NewSettings.Format.FormatLayout) };
		ASSERT(format_info.IsSupported());
		ASSERT(format_info.SupportsUsage(NewSettings.Format.ValueType, ResourceFormatUsageFlags::DISPLAYABLE));
		// TODO : log error
		std::optional<std::uint32_t> api_enum_value{ format_info.GetAPIEnumValue(NewSettings.Format.ValueType).value_or(DXGI_FORMAT_UNKNOWN) };
		if (api_enum_value.has_value())
		{
			new_format = static_cast<DXGI_FORMAT>(api_enum_value.value());
			LOG_INFO(DXGIConstants::DXGI_LOGGER, "Changing swapchain buffer format from to {} {}.", format_info.GetName(), fmt::underlying(NewSettings.Format.ValueType));
		}
		else
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get API enum value for format {} {}.", format_info.GetName(), fmt::underlying(NewSettings.Format.ValueType));
		}
	}

	// Instead of recomputing the flags, use the cached one set by InitializeSwapChain
	ASSERT_EQUAL(SwapChainFlagsDXGI, SwapChainCreationFlagsToDXGI_SWAP_CHAIN_FLAG(CurrentCreationSettings.CreationFlags));


	// TODO : free all references to backbuffers before resizing swapchain
	// In D3D11, you could call ID3D11DeviceContext::ClearState, but this approach doesn't exist for D3D12

	// Normally, preserve existing buffers count, formats and swapchain flags
	// If you created it using CreateSwapchainForComposition, this is forbidden
	if (IsOverlaySwapchain() || GetFullScreenState()  == ScreenMode::WINDOWED)
	{
		ASSERT(NewSettings.Width > 0);
		ASSERT(NewSettings.Height > 0);
		// Specify explicit width and height

		// Some flags can not be changed during a call to ResizeBuffers. They must remain identical to the swapchain's creation flags
		// Otherwise a E_INVALIDARG error will be returned
		if (FAILED(SwapChain->ResizeBuffers(new_buffer_count, static_cast<::UINT>(NewSettings.Width), static_cast<::UINT>(NewSettings.Height), new_format, SwapChainFlagsDXGI)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "ResizeBuffers failed.");
			return;
		}
	}
	else
	{
		// Make width and height match HWND's client area

		// Some flags can not be changed during a call to ResizeBuffers. They must remain identical to the swapchain's creation flags
		// Otherwise a E_INVALIDARG error will be returned
		if (FAILED(SwapChain->ResizeBuffers(new_buffer_count, static_cast<::UINT>(NewSettings.Width), static_cast<::UINT>(NewSettings.Height), new_format, SwapChainFlagsDXGI)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "ResizeBuffers failed.");
			return;
		}
	}

	if (change_buffer_count)
	{
		CurrentCreationSettings.BufferSettings.BufferCount = new_buffer_count;
	}

	if (change_format)
	{
		CurrentCreationSettings.BufferSettings.Format = NewSettings.Format;
	}

	if (NewSettings.Width > 0 && NewSettings.Height > 0)
	{
		CurrentCreationSettings.BufferSettings.Width = NewSettings.Width;
		CurrentCreationSettings.BufferSettings.Height = NewSettings.Height;
	}
	else
	{
		Earendil::Result<DXGI_SWAP_CHAIN_DESC, std::string> desc{ GetSwapChainDesc() };
		if (desc.IsError())
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "{}", desc.ErrorValue());
			return;
		}
		else
		{
			CurrentCreationSettings.BufferSettings.Width = desc.ValidValue().BufferDesc.Width;
			CurrentCreationSettings.BufferSettings.Height = desc.ValidValue().BufferDesc.Height;
		}
	}

	LOG_INFO(DXGIConstants::DXGI_LOGGER, "Resized swapchain buffers to size : {}x{} ({} buffers).", CurrentCreationSettings.BufferSettings.Width, CurrentCreationSettings.BufferSettings.Height, CurrentCreationSettings.BufferSettings.BufferCount);

	/*
	
	The only difference between IDXGISwapChain::ResizeBuffers in Windows 8 versus Windows 7 is with flip presentation model swap chains that you create with the DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL or DXGI_SWAP_EFFECT_FLIP_DISCARD value set. In Windows 8, you must call ResizeBuffers to realize a transition between full-screen mode and windowed mode; otherwise, your next call to the IDXGISwapChain::Present method fails.
	
	*/
}

void DXGISwapChain::SetBufferCount(std::size_t NewBufferCount)
{
	SwapChainBufferSettings buffer_settings_copy{ CurrentCreationSettings.BufferSettings };
	buffer_settings_copy.BufferCount = NewBufferCount;
	ResizeSwapChain(buffer_settings_copy);
}

std::size_t DXGISwapChain::GetBufferCount() const
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

#if defined(EARENDIL_DEBUG)

	::UINT current_dxgi_buffer_count{ 0 };

#if DXGI_MAX_VERSION >= 2
	Earendil::Result<DXGI_SWAP_CHAIN_DESC1, std::string> desc_1{ GetSwapChainDesc_1() };
	if (desc_1.IsError())
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "{}", desc_1.ErrorValue());
		// Continue
	}
	else
	{
		current_dxgi_buffer_count = desc_1.ValidValue().BufferCount;
	}
#endif

	if (current_dxgi_buffer_count == 0)
	{
		Earendil::Result<DXGI_SWAP_CHAIN_DESC, std::string> desc{ GetSwapChainDesc() };
		if (desc.IsError())
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "{}", desc.ErrorValue());
			// Continue
		}
		else
		{
			current_dxgi_buffer_count = desc.ValidValue().BufferCount;
		}
	}

	ASSERT_EQUAL(CurrentCreationSettings.BufferSettings.BufferCount, current_dxgi_buffer_count);

#endif
	return CurrentCreationSettings.BufferSettings.BufferCount;
}

void DXGISwapChain::SetBufferFormat(ResourceFormat NewBufferFormat)
{
	SwapChainBufferSettings buffer_settings_copy{ CurrentCreationSettings.BufferSettings };
	buffer_settings_copy.Format = NewBufferFormat;
	ResizeSwapChain(buffer_settings_copy);
}

ResourceFormat DXGISwapChain::GetBufferFormat() const
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

	return CurrentCreationSettings.BufferSettings.Format;
}

void DXGISwapChain::SetMaxQueuedFramesLimit(std::size_t MaxFrames)
{
	ASSERT_N_EQUAL(SwapChain, nullptr);
	// Source : https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgidevice1-setmaximumframelatency
	// [0 ; 16]
	ASSERT(MaxFrames >= 0 && MaxFrames <= 16);

#if DXGI_MAX_VERSION >= 3
	// First, try to set it on the swapchain

	// The swapchain must have been created with DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT otherwise SetMaximumFrameLatency will return DXGI_ERROR_INVALID_CALL
	if (!HasFlag(CurrentCreationSettings.CreationFlags, SwapChainCreationFlags::WAIT_FOR_PRESENT))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "SetMaxQueuedFramesLimit was called on a swapchain without the WAIT_FOR_PRESENT flag. This value can not be changed from default if the flag is not present.");
		return;
	}

	::ComPtr<IDXGISwapChain2> swapchain_2{ nullptr };
	if (SUCCEEDED(SwapChain->QueryInterface(IID_PPV_ARGS(swapchain_2.GetAddressOf()))))
	{
		swapchain_2->SetMaximumFrameLatency(static_cast<::UINT>(MaxFrames));
		// TODO : log error
	}
	else
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get IDXGISwapChain2 from IDXGISwapChain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return;
	}

#endif
}

void DXGISwapChain::ResetMaxQueuedFramesLimitToDefault()
{
	// A value of 0 will reset to the default, which is 1 frame on DXGI
	SetMaxQueuedFramesLimit(0);
}

std::size_t DXGISwapChain::GetMaxQueuedFramesLimit() const
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

	// IDXGISwapChain2::GetMaximumFrameLatency can only be called on a swapchain created with DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT (will return DXGI_ERROR_INVALID_CALL)
	if (HasFlag(CurrentCreationSettings.CreationFlags, SwapChainCreationFlags::WAIT_FOR_PRESENT))
	{
#if DXGI_MAX_VERSION >= 3
		// First, try to get it on the swapchain

		::ComPtr<IDXGISwapChain2> swapchain_2{ nullptr };
		if (SUCCEEDED(SwapChain->QueryInterface(IID_PPV_ARGS(swapchain_2.GetAddressOf()))))
		{
			::UINT max_frame_latency{ 0 };
			if (FAILED(swapchain_2->GetMaximumFrameLatency(&max_frame_latency)))
			{
				LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get maximum frame latency using GetMaximumFrameLatency on IDXGISwapChain2 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
				return 0;
			}
			return max_frame_latency;
		}
		else
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get IDXGISwapChain2 from IDXGISwapChain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return 0;
		}
#endif
	}

	return 0;

	// Legacy, through an IDXGIDevice.
	// We can't use it as we create everything through a IDXGIFactory

	/*const D3D12GALService* const instance{D3D12GALService::GetInstance()};
	ASSERT_N_EQUAL(instance, nullptr);
	if (::ComPtr<ID3D12Device> d3d12_device{ instance->GetD3D12LogicalDevice() })
	{
		::ComPtr<IDXGIDevice> dxgi_device{ nullptr };
		if (FAILED(d3d12_device->QueryInterface(IID_PPV_ARGS(dxgi_device.GetAddressOf()))))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get IDXGIDevice from ID3D12Device : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return 0;
		}

		::ComPtr<IDXGIDevice1> dxgi_device_1{ nullptr };
		if (FAILED(dxgi_device->QueryInterface(IID_PPV_ARGS(dxgi_device_1.GetAddressOf()))))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get IDXGIDevice1 from IDXGIDevice : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return 0;
		}

		::UINT max_frame_latency{ 0 };
		if (FAILED(dxgi_device_1->GetMaximumFrameLatency(&max_frame_latency)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get maximum frame latency using GetMaximumFrameLatency on IDXGIDevice1 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return 0;
		}
		return max_frame_latency;
	}
	else
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get ID3D12Device from D3D12GALService instance.");
		return 0;
	}*/
}

void DXGISwapChain::SetLowestLatencyMaxQueuedFramesLimit()
{
	// Allowing only 1 queued frame is the only option to get the lowest latency in DXGI.
	// This both reduces latency and ensures that the application will only render after each VSYNC, minimizing power consumption.
	SetMaxQueuedFramesLimit(1);
}

void DXGISwapChain::WaitBlockingOnLastPresentFinished()
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

	if (!HasFlag(CurrentCreationSettings.CreationFlags, SwapChainCreationFlags::WAIT_FOR_PRESENT))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Tried to call WaitBlockingOnLastPresentFinished on a swapchain that was created without the flag WAIT_FOR_PRESENT.");
		return;
	}

#if DXGI_MAX_VERSION >= 3

	if (WaitableHandle)
	{
		LOG_DEBUG(DXGIConstants::DXGI_LOGGER, "Wait on swapchain present start.");
		::DWORD result{ ::WaitForSingleObjectEx(WaitableHandle, 1000 /* Milliseconds */, true)};

		// Signaled
		if (result == WAIT_OBJECT_0)
		{
			LOG_DEBUG(DXGIConstants::DXGI_LOGGER, "Wait on swapchain present ended.");
			return;
		}
		else if (result == WAIT_TIMEOUT)
		{
			LOG_WARN(DXGIConstants::DXGI_LOGGER, "Wait on swapchain present timed out.");
			return;
		}
		else if (result == WAIT_FAILED)
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Wait on swapchain present failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return;
		}
	}
	else
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Tried to call WaitBlockingOnLastPresentFinished on a swapchain that has invalid WaitableHandle.");
		return;
	}

#else
	LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Tried to call WaitBlockingOnLastPresentFinished on a swapchain that doesn't support DXGI 1.3+.");
#endif
}

Microsoft::WRL::ComPtr<IDXGISwapChain> DXGISwapChain::GetDXGISwapChain() const
{
	return SwapChain;
}

Microsoft::WRL::ComPtr<IDXGIOutput> DXGISwapChain::GetDXGIRestrictedOutput() const
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

#if DXGI_MAX_VERSION >= 2

	::ComPtr<IDXGISwapChain1> swapchain_1{ nullptr };
	if (FAILED(SwapChain->QueryInterface(swapchain_1.GetAddressOf())))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get IDXGISwapChain1 from IDXGISwapChain to get restricted output device : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return nullptr;
	}

	IDXGIOutput* actual_restricted_output{ nullptr };
	if (FAILED(swapchain_1->GetRestrictToOutput(&actual_restricted_output)))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get IDXGISwapChain1 restricted output : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return nullptr;
	}

	return actual_restricted_output;

#endif

	return GetDXGIRestrictedOutputFromCreationSettings();
}

Microsoft::WRL::ComPtr<IDXGIOutput> DXGISwapChain::GetDXGIRestrictedOutputFromCreationSettings() const
{
	std::shared_ptr<IGraphicsOutputDevice> restricted_output{ CurrentCreationSettings.RestrictedOutput.lock() };
	if (!restricted_output)
	{
		return nullptr;
	}

	std::shared_ptr<DXGIOutputDevice> dxgi_output{ std::dynamic_pointer_cast<DXGIOutputDevice>(restricted_output) };
	if (!dxgi_output)
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not cast current settings' RestrictedOutput to DXGIOutputDevice. Current restricted output name : '{}'.", restricted_output->GetName());
		return nullptr;
	}
	return dxgi_output->GetDXGIOutput();
}

SwapChainCreationSettings DXGISwapChain::GetCompatibleCreationSettings(const SwapChainCreationSettings& Settings) const
{
	ASSERT(Settings.BufferSettings.IsValid());
	// The window handle must be valid whether we are using CreateSwapChainForHwnd or CreateSwapChain
	ASSERT_N_EQUAL(Settings.Window, nullptr);

	D3D12GALService* const gal{ D3D12GALService::GetInstance() };
	ASSERT_N_EQUAL(gal, nullptr);

	const ResourceFormatInfo& format_info{ gal->GetFormatInfo(Settings.BufferSettings.Format.FormatLayout) };
	ASSERT(format_info.IsSupported());

	const ResourceFormatInfo::SupportInfo support_info{ format_info.GetSupportInfo().value() };
	auto resource_format_support{ support_info.PlatformAPIFormatPerValueType.find(Settings.BufferSettings.Format.ValueType) };
	ASSERT(resource_format_support != support_info.PlatformAPIFormatPerValueType.end());
	const ResourceFormatUsageFlags resource_usage_flags{ resource_format_support->second.first };
	ASSERT(HasFlag(resource_usage_flags, ResourceFormatUsageFlags::DISPLAYABLE));

	// We need to create a mutable copy, so that some extra flags can be added/removed automatically
	SwapChainCreationSettings settings_copy{ Settings };

	if (!SwapChainPresentTypeHelper::IsPresentTypeFlip(Settings.PresentType))
	{
		LOG_WARN(DXGIConstants::DXGI_LOGGER, "Requested swap chain present type is a not a flip mode. This might be less performant.");
		settings_copy.PresentType = SwapChainPresentTypeHelper::GetMatchingFlipPresentType(CurrentCreationSettings.PresentType);
	}
	else
	{
		// If using FLIP mode, at least two buffers are needed
		ASSERT(Settings.BufferSettings.BufferCount >= 2);
	}

	if (Settings.ScreenState == ScreenMode::FULLSCREEN_EXCLUSIVE)
	{
		LOG_WARN(::DXGIConstants::DXGI_LOGGER, "Creating a fullscreen exclusive swapchain is not recommended (see https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgiswapchain-setfullscreenstate#remarks).");
	}
	

	// If any alpha mode other than SwapChainAlphaMode::IGNORE_ALPHA is set, check that the swapchain has the OVERLAY creation flag.
	// These flags are not allowed for HWND swapchains (only for DirectComposition or CoreWindow swapchain).
	if (settings_copy.Alpha.has_value() && settings_copy.Alpha.value() != SwapChainAlphaMode::IGNORE_ALPHA)
	{
		ASSERT(HasFlag(settings_copy.CreationFlags, SwapChainCreationFlags::OVERLAY));
	}

	// If tearing/VRR is requested but not supported
	if (HasFlag(settings_copy.CreationFlags, SwapChainCreationFlags::ALLOW_TEARING_IF_SUPPORTED))
	{
		if (!gal->SupportsVariableRefreshRateTearingDisplay())
		{
			LOG_ERROR_BREAK(::DXGIConstants::DXGI_LOGGER, "Requested tearing for swap chain creation but tearing is not supported on this graphics device : '{}'.", gal->GetUsedGraphicsDevice()->GetDeviceDescription());

			// Remove the flag
			settings_copy.CreationFlags &= ~std::to_underlying(SwapChainCreationFlags::ALLOW_TEARING_IF_SUPPORTED);
		}
	}

	return settings_copy;
}

void DXGISwapChain::InitializeSwapChain(const Earendil::Graphics::SwapChainCreationSettings& Settings)
{
	ASSERT(Settings.BufferSettings.IsValid());
	// The window handle must be valid whether we are using CreateSwapChainForHwnd or CreateSwapChain
	ASSERT_N_EQUAL(Settings.Window, nullptr);

	if (SwapChain)
	{
		LOG_INFO(DXGIConstants::DXGI_LOGGER, "Called InitializeSwapchain while swap chain already exists. Deinitializing first.");
		DeinitializeSwapChain();
	}

	ASSERT_EQUAL(SwapChain, nullptr);

#if DXGI_MAX_VERSION >= 2

	ASSERT_EQUAL(WaitableHandle, INVALID_HANDLE_VALUE);

#endif

	D3D12GALService* const gal{ D3D12GALService::GetInstance() };
	ASSERT_N_EQUAL(gal, nullptr);

	std::shared_ptr<D3D12GraphicsLogicalDevice> d3d12_device{ std::dynamic_pointer_cast<D3D12GraphicsLogicalDevice>(gal->GetGraphicsLogicalDevice().lock()) };

	ASSERT_N_EQUAL(d3d12_device, nullptr);
	CurrentCreationSettings = GetCompatibleCreationSettings(Settings);
	ASSERT(CurrentCreationSettings.BufferSettings.IsValid());

#if DXGI_MAX_VERSION >= 2
	Microsoft::WRL::ComPtr<IDXGIFactory2> factory_2{ nullptr };
	Microsoft::WRL::ComPtr<IDXGISwapChain1> swap_chain1{ nullptr };

	if (FAILED(gal->GetDXGIFactory()->QueryInterface(IID_PPV_ARGS(factory_2.GetAddressOf()))))
	{
		LOG_ERROR_BREAK(::DXGIConstants::DXGI_LOGGER, "Could not get IDXGIFactory2 from IDXGIFactory1.");
	}

	// Support for overlay composited swapchain, hardware accelerated with MPO if available
	if (HasFlag(CurrentCreationSettings.CreationFlags, SwapChainCreationFlags::OVERLAY))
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
				LOG_ERROR_BREAK(::DXGIConstants::DXGI_LOGGER, "DwmIsCompositionEnabled failed. Assuming composition is not supported.");
			}
		}
		else
		{
			LOG_ERROR_BREAK(::DXGIConstants::DXGI_LOGGER, "DwmIsCompositionEnabled is not available on pre-Vista systems. Assuming composition is not supported.");
		}


		if (!dwm_composition_enabled)
		{
			LOG_ERROR_BREAK(::DXGIConstants::DXGI_LOGGER, "DWM doesn't support composition. Can not create OVERLAY swapchain.");
			return;
		}

		bool hardware_overlay_support{ false };

		const Earendil::Graphics::IGraphicsDevice& logical_device{ Owner.GetUnderlyingGraphicsDevice() };
		// If provided restricted output, just check this one
		if (!CurrentCreationSettings.RestrictedOutput.expired())
		{
			std::shared_ptr<Earendil::D3D12GAL::DXGIOutputDevice> dxgi_output{ std::dynamic_pointer_cast<Earendil::D3D12GAL::DXGIOutputDevice>(CurrentCreationSettings.RestrictedOutput.lock()) };
			ASSERT_N_EQUAL(dxgi_output, nullptr);

			// TODO : this is just for performance recommendation but overlay should be created either way
			if (!dxgi_output->SupportsHardwareMultiplaneOverlayComposition(CurrentCreationSettings.BufferSettings.Format))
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


				if (!dxgi_output->SupportsHardwareMultiplaneOverlayComposition(CurrentCreationSettings.BufferSettings.Format))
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
		DXGI_SWAP_CHAIN_DESC1 desc1{ Earendil::D3D12GAL::SwapChainCreationSettingsToDXGI1(CurrentCreationSettings) };
		// DXGI_SWAP_CHAIN_FLAG_FOREGROUND_LAYER shouldn't be used, even for overlay, as it is only used by CoreWindow (UWP).
		// For DirectComposition and win32, this shouldn't be set.
		DXGI_SWAP_CHAIN_FULLSCREEN_DESC fullscreen_desc{ Earendil::D3D12GAL::SwapChainCreationSettingsToDXGI_SWAP_CHAIN_FULLSCREEN_DESC(CurrentCreationSettings) };

		std::shared_ptr<DXGIOutputDevice> restricted_output{ std::dynamic_pointer_cast<DXGIOutputDevice>(CurrentCreationSettings.RestrictedOutput.lock()) };


		// This flag shouldn't be set, see above
		ASSERT_EQUAL(desc1.Flags & DXGI_SWAP_CHAIN_FLAG_FOREGROUND_LAYER, 0);

		// D3D11 and previous would take the ID3D12Device as the 1st parameter for CreateSwapChainXXX. For D3D12, it is the direct command queue.

		// If overlay swapchain is needed, create it to be compatible with DirectComposition
		if (HasFlag(CurrentCreationSettings.CreationFlags, SwapChainCreationFlags::OVERLAY))
		{
			// See https://learn.microsoft.com/en-us/windows/uwp/gaming/multisampling--scaling--and-overlay-swap-chain
			// Don't use CreateSwapChainForCoreWindow as it is for CoreWindow (UWP) only, use DirectComposition

			// See : https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_2/nf-dxgi1_2-idxgifactory2-createswapchainforcomposition
			// DirectComposition only supports FLIP types
			ASSERT(Earendil::Graphics::SwapChainPresentTypeHelper::IsPresentTypeFlip(CurrentCreationSettings.PresentType));
			// See windows documentation : https://learn.microsoft.com/fr-fr/windows/win32/api/dxgi1_2/nf-dxgi1_2-idxgifactory2-createswapchainforcomposition
			// A composition swapchain should use DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL (what about FLIP_DISCARD)
			// A composition swapchain should use DXGI_SCALING_STRETCH
			if (FAILED(factory_2->CreateSwapChainForComposition(d3d12_device->GetDirectQueue().GetD3D12CommandQueue().Get(), &desc1, restricted_output ? restricted_output->GetDXGIOutput().Get() : nullptr, swap_chain1.GetAddressOf())))
			{
				LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not create DXGI1.2 DirectComposition overlay swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
				return;
			}
		}
		else if (FAILED(factory_2->CreateSwapChainForHwnd(d3d12_device->GetDirectQueue().GetD3D12CommandQueue().Get(), static_cast<HWND>(Settings.Window), &desc1, &fullscreen_desc, restricted_output ? restricted_output->GetDXGIOutput().Get() : nullptr, swap_chain1.GetAddressOf())))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not create DXGI1.2 HWND swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return;
		}

		SwapChainFlagsDXGI = desc1.Flags;

		if (HasFlag(CurrentCreationSettings.CreationFlags, SwapChainCreationFlags::WAIT_FOR_PRESENT))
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


		if (FAILED(factory_2->MakeWindowAssociation(static_cast<::HWND>(Settings.Window), 0)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not associate DXGI factory with window : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}

		SwapChain = swap_chain1;
	}

#else

	if (!SwapChain)
	{
		// If execution reaches this point, either DXGI1.2 isn't available or getting the IDXGIFactory2 failed, an overlay swapchain can't be created
		if (HasFlag(CurrentCreationSettings.CreationFlags, SwapChainCreationFlags::OVERLAY))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Swapchain was requested for OVERLAY but it isn't supported.");
			// Remove the flag
			CurrentCreationSettings.CreationFlags &= ~std::to_underlying(SwapChainCreationFlags::OVERLAY);
		}
	}

#endif

	if (!SwapChain)
	{
		// Fallback method if DXGI1.2+ is not available or if any of the methods above failed

		ASSERT_EQUAL(HasFlag(CurrentCreationSettings.CreationFlags, SwapChainCreationFlags::OVERLAY), false);

		if (!CurrentCreationSettings.RestrictedOutput.expired())
		{
			LOG_WARN(DXGIConstants::DXGI_LOGGER, "Fallback to DXGI1.0 CreateSwapChain. The provided output ({}) to restrict content to could not be used.", Settings.RestrictedOutput.lock()->GetName());
		}

		// Since D3D 11.3 DXGIFactory::CreateSwapChain is not recommended anymore
		Microsoft::WRL::ComPtr<IDXGISwapChain> swap_chain{ nullptr };
		DXGI_SWAP_CHAIN_DESC desc{ Earendil::D3D12GAL::SwapChainCreationSettingsToDXGI(CurrentCreationSettings, Settings.Window) };

		// D3D11 and previous would take the ID3D12Device as the 1st parameter. For D3D12, it is the direct command queue.
		if (FAILED(gal->GetDXGIFactory()->CreateSwapChain(d3d12_device->GetDirectQueue().GetD3D12CommandQueue().Get(), &desc, swap_chain.GetAddressOf())))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not create DXGI1.0 swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return;
		}

		SwapChainFlagsDXGI = desc.Flags;

		if (FAILED(gal->GetDXGIFactory()->MakeWindowAssociation(static_cast<::HWND>(Settings.Window), 0)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not associate DXGI factory with window : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}

		SwapChain = swap_chain;
	}

#if DXGI_MAX_VERSION >= 3

	ASSERT_EQUAL(WaitableHandle, INVALID_HANDLE_VALUE);

	if (HasFlag(CurrentCreationSettings.CreationFlags, SwapChainCreationFlags::WAIT_FOR_PRESENT))
	{
		::ComPtr<IDXGISwapChain2> swapchain_2{ nullptr };
		if (SUCCEEDED(SwapChain->QueryInterface(IID_PPV_ARGS(swapchain_2.GetAddressOf()))))
		{
			// Will only be nullptr if the swapchain was created without the flag DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT, which has been checked above
			WaitableHandle = swapchain_2->GetFrameLatencyWaitableObject();
			ASSERT_N_EQUAL(WaitableHandle, INVALID_HANDLE_VALUE);
		}
	}

#endif
}

void DXGISwapChain::DeinitializeSwapChain()
{
	if (SwapChain)
	{
		if (GetFullScreenState() != ScreenMode::FULLSCREEN_EXCLUSIVE)
		{
			return;
		}

		if (FAILED(SwapChain->SetFullscreenState(false, nullptr)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Failed to set swapchain back to windowed during release : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return;
		}
		else
		{
			LOG_INFO(DXGIConstants::DXGI_LOGGER, "Swapchain was in fullscreen exclusive mode, setting it back to windowed during release.");
		}
		SwapChain = nullptr;
	}

#if DXGI_MAX_VERSION >= 3

	if (WaitableHandle)
	{
		if (!::CloseHandle(WaitableHandle))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "CloseHandle failed on swapchain's waitable object : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return;
		}
		WaitableHandle = INVALID_HANDLE_VALUE;
	}

#endif
}

void DXGISwapChain::SetScreenStateWindowed(std::size_t Width, std::size_t Height)
{
	ASSERT_N_EQUAL(SwapChain, nullptr);
	// This method shouldn't be called on a swapchain that isn't associated with a window
	ASSERT_N_EQUAL(CurrentCreationSettings.Window, nullptr);

	const ScreenMode current_screen_mode{ GetFullScreenState() };

	// TODO : if already in WINDOWED mode and same resolution settings, ignore and log warning
	if (current_screen_mode == ScreenMode::WINDOWED)
	{
		LOG_WARN(DXGIConstants::DXGI_LOGGER, "Swapchain is already WINDOWED, it is useless to request this screen state again.");
		return;
	}

	if (std::shared_ptr<IPlatformWindow> window{ Earendil::Windows::GetWindow(CurrentCreationSettings.Window) })
	{
		// Don't resize, let ResizeTarget do it
		// TODO : do it for composition swapchains
		window->SetScreenMode(ScreenMode::WINDOWED, false);
	}
	else
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not find any window with swapchain handle : '{}'.", CurrentCreationSettings.Window);
		return;
	}

	// If current mode was FULLSCREEN_EXCLUSIVE correctly transition back to windowed
	// If current mode was FULLSCREEN, then it was already windowed under the hood
	if (current_screen_mode == ScreenMode::FULLSCREEN_EXCLUSIVE)
	{
		// Query the actual DXGI fullscreen exclusive state
		::BOOL was_fullscreen_exclusive{ false };
		if (FAILED(SwapChain->GetFullscreenState(&was_fullscreen_exclusive, nullptr)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could get swapchain fullscreen exclusive state : '{}'", Earendil::Windows::GetLastErrorCodeString());
			return;
		}
		ASSERT(was_fullscreen_exclusive);

		// The IDXGIOutput parameter must be nullptr if fullscreen state is false
		if (FAILED(SwapChain->SetFullscreenState(FALSE, nullptr)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not set swapchain to windowed : '{}'", Earendil::Windows::GetLastErrorCodeString());
			return;
		}

		::BOOL is_fullscreen_exclusive{ false };
		if (FAILED(SwapChain->GetFullscreenState(&is_fullscreen_exclusive, nullptr)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get swapchain exclusive fullscreen state after returning to WINDOWED : '{}'", Earendil::Windows::GetLastErrorCodeString());
			return;
		}
		ASSERT(!is_fullscreen_exclusive);
	}
	else if (current_screen_mode == ScreenMode::FULLSCREEN)
	{
		// Query the actual DXGI fullscreen exclusive state
		::BOOL is_fullscreen_exclusive{ false };
		if (FAILED(SwapChain->GetFullscreenState(&is_fullscreen_exclusive, nullptr)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get current swapchain fullscreen exclusive state : '{}'", Earendil::Windows::GetLastErrorCodeString());
			return;
		}
		ASSERT_EQUAL(is_fullscreen_exclusive, false);
	}
	else
	{
		// WINDOWED case already handled
		UNREACHEABLE();
	}

	// If was FULLSCREEN or FULLSCREEN_EXCLUSIVE, set to WINDOWED
	CurrentCreationSettings.ScreenState = ScreenMode::WINDOWED;

	if (Width != CurrentCreationSettings.BufferSettings.Width || Height != CurrentCreationSettings.BufferSettings.Height)
	{
		if (HasFlag(CurrentCreationSettings.CreationFlags, SwapChainCreationFlags::OVERLAY))
		{
			if (std::shared_ptr<IPlatformWindow> window{ Earendil::Windows::GetWindow(CurrentCreationSettings.Window) })
			{
				window->SetScreenMode(ScreenMode::WINDOWED, true);
			}
			else
			{
				LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not find any window with overlay swapchain handle : '{}'.", CurrentCreationSettings.Window);
				return;
			}
		}
		else
		{
			DXGI_MODE_DESC mode_desc
			{
				.Width = static_cast<UINT>(Width),
				.Height = static_cast<UINT>(Height),
				.RefreshRate = {.Numerator = 0, .Denominator = 0}, // Use best available refresh rate ?
				.Format = DXGI_FORMAT_UNKNOWN, // Use the current format
			};

			// Will resize window and changes the display mode, without having to call SetWindowPos
			// For a composition swapchain or a UWP app (not supported), this will fail, resize the window
			SwapChain->ResizeTarget(&mode_desc);
		}

		// If the app has correctly implemented window resize through the WM_MESSAGE, as the window was resized, the buffers should be resized
		// Otherwise, call ResizeBuffers manually here
	}

	ASSERT_EQUAL(GetFullScreenState(), ScreenMode::WINDOWED);
}

void Earendil::D3D12GAL::DXGISwapChain::SetScreenStateFullscreenExclusive()
{
	ASSERT_N_EQUAL(SwapChain, nullptr);
	// This method shouldn't be called on a swapchain that isn't associated with a window, even for fullscreen exclusive
	ASSERT_N_EQUAL(CurrentCreationSettings.Window, nullptr);

	// No need to resize window, just
	if (std::shared_ptr<IPlatformWindow> window{ Earendil::Windows::GetWindow(CurrentCreationSettings.Window) })
	{
		// Don't resize, let ResizeTarget do it
		window->SetScreenMode(ScreenMode::FULLSCREEN_EXCLUSIVE, false);
	}
	else
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not find any window with swapchain handle : '{}'.", CurrentCreationSettings.Window);
		return;
	}

	// If already in FULLSCREEN_EXCLUSIVE mode and same settings, ignore and log warning
	if (GetFullScreenState() == ScreenMode::FULLSCREEN_EXCLUSIVE)
	{
		LOG_WARN(DXGIConstants::DXGI_LOGGER, "Swapchain is already FULLSCREEN_EXCLUSIVE, it is useless to request this screen state again.");
		return;
	}

	Earendil::Result<DXGI_SWAP_CHAIN_DESC, std::string> desc{ GetSwapChainDesc() };
	if (desc.IsError())
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "{}", desc.ErrorValue());
		return;
	}
	else
	{
		ASSERT_N_EQUAL(desc.ValidValue().Flags & DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH, 0);
	}

	// See : https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_2/nf-dxgi1_2-idxgiswapchain1-setrotation
	// SetRotation isn't supported for rotating the back buffers for flip-model swap chains that you present in full-screen mode.
	// In this situation, SetRotation doesn't fail, but you must ensure that you specify no rotation (DXGI_MODE_ROTATION_IDENTITY) for the swap chain.
	// Otherwise, when you call IDXGISwapChain1::Present1 or IDXGISwapChain::Present to present a frame, the presentation fails.
	if (IsRotationSupported() && GetRotation() != MonitorRotation::ROTATION_IDENTITY)
	{
		SetRotation(MonitorRotation::ROTATION_IDENTITY);
	}

	DXGI_MODE_DESC mode_desc{};
	// Recommended by https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgiswapchain-resizetarget
	mode_desc.Format = DXGI_FORMAT_UNKNOWN;
	mode_desc.Width = 0;
	mode_desc.Height = 0;
	mode_desc.RefreshRate = DXGI_RATIONAL{ .Numerator = 0, .Denominator = 0 };
	// TODO : initialize correctly

	// First, call IDXGISwapChain::ResizeTarget

	// If the error code is DXGI_STATUS_MODE_CHANGE_IN_PROGRESS :
	// - Another fullscreen exclusive transition is already occurring
	if (FAILED(SwapChain->ResizeTarget(&mode_desc)))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Initial ResizeTarget failed when setting to fullscreen exclusive (resolution w x h : {} x {}, refresh rate : {}/{}, format : {}) : '{}'.", mode_desc.Width, mode_desc.Height, mode_desc.RefreshRate.Numerator, mode_desc.RefreshRate.Denominator, fmt::underlying(mode_desc.Format), Earendil::Windows::GetLastErrorCodeString());
		return;
	}
	::ComPtr<IDXGIOutput> dxgi_restricted_output{ GetDXGIRestrictedOutput() };

	// If the error code is DXGI_ERROR_NOT_CURRENTLY_AVAILABLE :
	// - The output window is occluded
	// - The output window does not have keyboard focus
	// - Another application is already in full-screen mode
	// If the error code is DXGI_STATUS_MODE_CHANGE_IN_PROGRESS :
	// - Another fullscreen exclusive transition is already occurring
	if (FAILED(SwapChain->SetFullscreenState(true, dxgi_restricted_output.Get())))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "SetFullscreenState failed when setting to fullscreen exclusive (resolution w x h : {} x {}, refresh rate : {}/{}, format : {}) : '{}'.", mode_desc.Width, mode_desc.Height, mode_desc.RefreshRate.Numerator, mode_desc.RefreshRate.Denominator, fmt::underlying(mode_desc.Format), Earendil::Windows::GetLastErrorCodeString());
		return;
	}

	// Will trigger WM_SIZE which will be processed to call ResizeBuffers

	// Set RefreshRate to 0, which is a no-op (not as costly as previous ResizeTarget), to make fullscreen exclusive swapchain use the monitor's actual refresh rate
	mode_desc.RefreshRate = DXGI_RATIONAL{ .Numerator = 0, .Denominator = 0 };
	if (FAILED(SwapChain->ResizeTarget(&mode_desc)))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Final ResizeTarget failed when setting to fullscreen exclusive (resolution w x h : {} x {}, refresh rate : AUTO, format : {}) : '{}'.", mode_desc.Width, mode_desc.Height, mode_desc.RefreshRate.Numerator, mode_desc.RefreshRate.Denominator, fmt::underlying(mode_desc.Format), Earendil::Windows::GetLastErrorCodeString());
		return;
	}

	CurrentCreationSettings.ScreenState = ScreenMode::FULLSCREEN_EXCLUSIVE;

	ASSERT_EQUAL(GetFullScreenState(), ScreenMode::FULLSCREEN_EXCLUSIVE);
}

void Earendil::D3D12GAL::DXGISwapChain::SetScreenStateFullscreenWindowed()
{
	ASSERT_N_EQUAL(SwapChain, nullptr);
	// This method shouldn't be called on a swapchain that isn't associated with a window
	ASSERT_N_EQUAL(CurrentCreationSettings.Window, nullptr);
	// Fullscreen windowed is only performant with FLIP present types, as it bypasses the DWM composition
	ASSERT(SwapChainPresentTypeHelper::IsPresentTypeFlip(CurrentCreationSettings.PresentType));

	const ScreenMode current_screen_mode{ GetFullScreenState() };

	// TODO : handle other display mode or refresh rates changes
	if (current_screen_mode == ScreenMode::FULLSCREEN)
	{
		LOG_WARN(DXGIConstants::DXGI_LOGGER, "Swapchain is already FULLSCREEN, it is useless to request this screen state again.");
		return;
	}

	if (std::shared_ptr<IPlatformWindow> window{ Earendil::Windows::GetWindow(CurrentCreationSettings.Window) })
	{
		window->SetScreenMode(ScreenMode::FULLSCREEN, true);
	}
	else
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not find any window with swapchain handle : '{}'.", CurrentCreationSettings.Window);
		return;
	}


	// First, query monitor resolution
	::LONG monitor_width{ 0 };
	::LONG monitor_height{ 0 };
	if (::ComPtr<IDXGIOutput> dxgi_restricted_output{ GetDXGIRestrictedOutput() })
	{
		DXGI_OUTPUT_DESC desc;
		dxgi_restricted_output->GetDesc(&desc);
		if (desc.AttachedToDesktop)
		{
			monitor_width = desc.DesktopCoordinates.right - desc.DesktopCoordinates.left;
			monitor_height = desc.DesktopCoordinates.bottom - desc.DesktopCoordinates.right;
		}
	}

	const ::HWND hwnd{ static_cast<::HWND>(CurrentCreationSettings.Window) };

	// If no restricted output provided, find the nearest monitor's resolution
	if (monitor_width == 0 || monitor_height == 0)
	{
		
		::HMONITOR monitor{ ::MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST) };
		::MONITORINFO mi{ sizeof(mi) };
		GetMonitorInfo(monitor, &mi);

		monitor_width = mi.rcMonitor.right - mi.rcMonitor.left;
		monitor_height = mi.rcMonitor.bottom - mi.rcMonitor.top;
	}

	// TODO : resize window

	LOG_INFO(DXGIConstants::DXGI_LOGGER, "Switching to FULLSCREEN (windowed) mode with screen resolution {}x{}.", monitor_width, monitor_height);

	// If current mode was FULLSCREEN_EXCLUSIVE correctly transition back to windowed
	// If current mode was WINDOWED, then it was already windowed under the hood
	if (current_screen_mode == ScreenMode::FULLSCREEN_EXCLUSIVE)
	{
		// Query the actual DXGI fullscreen exclusive state
		::BOOL was_fullscreen_exclusive{ false };
		if (FAILED(SwapChain->GetFullscreenState(&was_fullscreen_exclusive, nullptr)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could get swapchain fullscreen exclusive state : '{}'", Earendil::Windows::GetLastErrorCodeString());
			return;
		}
		ASSERT(was_fullscreen_exclusive);

		// The IDXGIOutput parameter must be nullptr if fullscreen state is false
		if (FAILED(SwapChain->SetFullscreenState(FALSE, nullptr)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not set swapchain to windowed : '{}'", Earendil::Windows::GetLastErrorCodeString());
			return;
		}

		::BOOL is_fullscreen_exclusive{ false };
		if (FAILED(SwapChain->GetFullscreenState(&is_fullscreen_exclusive, nullptr)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get swapchain exclusive fullscreen state after returning to WINDOWED : '{}'", Earendil::Windows::GetLastErrorCodeString());
			return;
		}
		ASSERT(!is_fullscreen_exclusive);
	}
	else if (current_screen_mode == ScreenMode::WINDOWED)
	{
		// Query the actual DXGI fullscreen exclusive state
		::BOOL is_fullscreen_exclusive{ false };
		if (FAILED(SwapChain->GetFullscreenState(&is_fullscreen_exclusive, nullptr)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get current swapchain fullscreen exclusive state : '{}'", Earendil::Windows::GetLastErrorCodeString());
			return;
		}
		ASSERT_EQUAL(is_fullscreen_exclusive, false);
	}
	else
	{
		// FULLSCREEN case already handled
		UNREACHEABLE();
	}

	// If was FULLSCREEN_EXCLUSIVE or WINDOWED, set to FULLSCREEN
	CurrentCreationSettings.ScreenState = ScreenMode::FULLSCREEN;

	if (monitor_width != CurrentCreationSettings.BufferSettings.Width || monitor_height != CurrentCreationSettings.BufferSettings.Height)
	{
		

		if (HasFlag(CurrentCreationSettings.CreationFlags, SwapChainCreationFlags::OVERLAY))
		{
			if (std::shared_ptr<IPlatformWindow> window{ Earendil::Windows::GetWindow(CurrentCreationSettings.Window) })
			{
				window->SetScreenMode(ScreenMode::WINDOWED, true);
			}
			else
			{
				LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not find any window with overlay swapchain handle : '{}'.", CurrentCreationSettings.Window);
				return;
			}
		}
		else
		{
			DXGI_MODE_DESC mode_desc
			{
				.Width = static_cast<::UINT>(monitor_width),
				.Height = static_cast<::UINT>(monitor_height),
				.RefreshRate = {.Numerator = 0, .Denominator = 0}, // Use best available refresh rate ?
				.Format = DXGI_FORMAT_UNKNOWN, // Use the current format
			};

			// This will resize the window
			// For a composition swapchain or a UWP app (not supported), this will fail, resize the window
			SwapChain->ResizeTarget(&mode_desc);
		}

		// If the app has correctly implemented window resize through the WM_MESSAGE, as the window was resized, the buffers should be resized
		// Otherwise, call ResizeBuffers manually here

		SwapChainBufferSettings new_buffer_settings
		{
			.Width = static_cast<std::size_t>(monitor_width),
			.Height = static_cast<std::size_t>(monitor_height),
			.BufferCount = CurrentCreationSettings.BufferSettings.BufferCount,
			.Format = CurrentCreationSettings.BufferSettings.Format
		};

		// Resize buffers
		ResizeSwapChain(new_buffer_settings);
	}

	ASSERT_EQUAL(GetFullScreenState(), ScreenMode::FULLSCREEN);
}

bool Earendil::D3D12GAL::DXGISwapChain::CanSwitchFullscreenWindowed() const
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

	return HasFlag(CurrentCreationSettings.CreationFlags, SwapChainCreationFlags::ALLOW_CHANGE_FULLSCREEN_STATE);
}

bool Earendil::D3D12GAL::DXGISwapChain::IsOverlaySwapchain() const
{
#if DXGI_MAX_VERSION >= 2
	// CreateSwapChainForCompositon has been added in DXGI1.2
	// This flag indicates that the swapchain was created for composition
	return HasFlag(CurrentCreationSettings.CreationFlags, SwapChainCreationFlags::OVERLAY);
#else
	// If < 1.2, regular HWND swapchain
	return false;
#endif
}

#if DXGI_MAX_VERSION >= 2

Earendil::Result<DXGI_SWAP_CHAIN_DESC1, std::string> Earendil::D3D12GAL::DXGISwapChain::GetSwapChainDesc_1() const
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

	ComPtr<IDXGISwapChain1> swap_chain_1{ nullptr };
	if (SUCCEEDED(SwapChain->QueryInterface(IID_PPV_ARGS(swap_chain_1.GetAddressOf()))))
	{
		DXGI_SWAP_CHAIN_DESC1 desc_1{};
		if (FAILED(swap_chain_1->GetDesc1(&desc_1)))
		{
			return Earendil::Error(std::format("Could not get DXGI_SWAP_CHAIN_DESC1 from IDXGISwapChain1 : '{}'.", Earendil::Windows::GetLastErrorCodeString()));
		}
		return Earendil::Valid(desc_1);
	}
	else
	{
		return Earendil::Error(std::format("Could not get IDXGISwapChain1 from IDXGISwapChain : '{}'.", Earendil::Windows::GetLastErrorCodeString()));
	}
}

Earendil::Result<DXGI_SWAP_CHAIN_FULLSCREEN_DESC, std::string> Earendil::D3D12GAL::DXGISwapChain::GetSwapChainFullScreenDesc() const
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

	ComPtr<IDXGISwapChain1> swap_chain_1{ nullptr };
	if (SUCCEEDED(SwapChain->QueryInterface(IID_PPV_ARGS(swap_chain_1.GetAddressOf()))))
	{
		DXGI_SWAP_CHAIN_FULLSCREEN_DESC fullscreen_desc{};
		if (FAILED(swap_chain_1->GetFullscreenDesc(&fullscreen_desc)))
		{
			return Earendil::Error(std::format("Could not get DXGI_SWAP_CHAIN_FULLSCREEN_DESC from IDXGISwapChain1 : '{}'.", Earendil::Windows::GetLastErrorCodeString()));
		}
		return Earendil::Valid(fullscreen_desc);
	}
	else
	{
		return Earendil::Error(std::format("Could not get IDXGISwapChain1 from IDXGISwapChain : '{}'.", Earendil::Windows::GetLastErrorCodeString()));
	}
}

#endif

Earendil::Result<DXGI_SWAP_CHAIN_DESC, std::string> DXGISwapChain::GetSwapChainDesc() const
{
	ASSERT_N_EQUAL(SwapChain, nullptr);

	DXGI_SWAP_CHAIN_DESC desc{};
	if (FAILED(SwapChain->GetDesc(&desc)))
	{
		return Earendil::Error(std::format("Could not get DXGI_SWAP_CHAIN_DESC from IDXGISwapChain : '{}'.", Earendil::Windows::GetLastErrorCodeString()));
	}
	return Earendil::Valid(desc);
}
