#include "DXGIOutputDevice.h"

#include "DXGIVersion.h" // DXGI_MAX_VERSION
#include "DXGIUtils.h" // ResourceFormatToDXGI_FORMAT
#include "DXGIConstants.h" // DXGIConstants
#include "../D3D12GALService.h" // D3D12GALService
#include <common/Utils_Windows.h> // WCharStrToString, GetLastErrorCodeString
#include <graphics/Color_Windows.h> // GetDisplayColorProperties, WINDOWS_SUPPORTED_HDR_STANDARDS
#include <graphics/IDisplayManagementService.h> // IDisplayManagementService
#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT
#include <common/Logger.h> // LOG_ERROR_BREAK, LOG_DEBUG, LOG_WARN
#include <service/ServiceRegistry.h> // ServiceRegistry

#include <utility> // std::move
#include <format> // std::format


using Microsoft::WRL::ComPtr;
using namespace Earendil::D3D12GAL;
using namespace Earendil::Graphics;
using namespace Earendil::Service;

Earendil::D3D12GAL::DXGIOutputDevice::DXGIOutputDevice(Microsoft::WRL::ComPtr<IDXGIOutput> Output, const Earendil::Graphics::IGraphicsDevice& GraphicsDevice) : Output{ Output }, GraphicsDevice{ GraphicsDevice }
{
	ASSERT_N_EQUAL(Output, nullptr);
	InitializeOutputProperties();
}

void DXGIOutputDevice::InitializeOutputProperties()
{
	ASSERT_N_EQUAL(Output, nullptr);

	// Reset all properties
	this->OutputUserFriendlyName = {};
	this->OutputUniqueID = {};
	this->OutputDesktopRect = DesktopRect{ 0, 0, 0, 0 };
	this->Active = false;
	this->OutputMonitor = nullptr;
	this->OutputDisplayRotation = MonitorRotation::ROTATION_IDENTITY;
	this->SupportsMPOHardwareComposition = DXGIOutputSupportsHardwareMultiplaneOverlay();

	// TODO : use IDXGIOutput6::CheckHardwareCompositionSupport() to check for hardware-accelerated scaling/display without software blit in windowed or fullscreen
	// This is not the same as SupportsMPOHardwareComposition
	// CheckHardwareCompositionSupport just checks for fullscreen stretching

	// See: https://www.intel.cn/content/dam/develop/external/us/en/documents/tutorial-migrating-your-aps-to-directx-12-part-4-599498.pdf



#if DXGI_MAX_VERSION >= 6
	ComPtr<IDXGIOutput6> output_6{ nullptr };
	if (SUCCEEDED(Output->QueryInterface(IID_PPV_ARGS(output_6.GetAddressOf()))))
	{
		// SupportsOverlays : Checks whether the output supports multiplane overlays (MPO) at all
		// CheckOverlaySupport : Checks whether the output supports MPO (and scaling) for a specific format
		// - DXGI_OVERLAY_SUPPORT_FLAG_DIRECT : MPO is supported for this format, 1:1 display resolution
		// - DXGI_OVERLAY_SUPPORT_FLAG_SCALING : MPO is supported for this format, with scaling/stretching if resolutions no
		// TODO : only require IDXGIOutput2
		this->SupportsMPOHardwareComposition = output_6->SupportsOverlays();

		DXGI_OUTPUT_DESC1 desc_1{};
		if (SUCCEEDED(output_6->GetDesc1(&desc_1)))
		{
			this->OutputUniqueID = Earendil::Windows::WCharStrToString(desc_1.DeviceName);			

			/*
			desc_1.AttachedToDesktop can be false :
			- if the monitor is physically connected but disabled in display settings.
			- if the monitor is in standby or disconnected logically.
			- if the GPU output is available but not mapped to the desktop.
			If the monitor is on and mapped to the windows desktop, it should be true.

			Trying to set a swapchain to fullscreen exclusive on a monitor that isn't attached to desktop with IDXGISwapChain::SetFullscreenState(true, ...) will result in DXGI_ERROR_NOT_CURRENTLY_AVAILABLE.

			*/
			if (desc_1.AttachedToDesktop)
			{
				// See : https://learn.microsoft.com/en-us/windows/win32/gdi/window-coordinate-system
				// Windows coordinates increase left to right and top to bottom
				// This is cached but it will become invalid at runtime after WM_DISPLAYCHANGE is received
				this->OutputDesktopRect = DesktopRect{
					.MinCornerX = desc_1.DesktopCoordinates.left,
					.MinCornerY = desc_1.DesktopCoordinates.top,
					.MaxCornerX = desc_1.DesktopCoordinates.right,
					.MaxCornerY = desc_1.DesktopCoordinates.bottom
				};
				this->Active = true;
			}
			else
			{
				this->OutputDesktopRect = DesktopRect{ 0, 0, 0, 0 };
				this->Active = false;
			}
			// Cached windows monitor handle, will become invalid after WM_DISPLAYCHANGE is received
			// Can be nullptr if no monitor is connected to the GPU (headless rendering), disabled from the OS settings, or when using WARP or reference software rasterizer (the virtual output has no HMONITOR valid value)
			this->OutputMonitor = desc_1.Monitor;
			if (desc_1.Monitor != nullptr)
			{
				Earendil::Result<std::string, std::string> result{ Earendil::Windows::GetMonitorUserFriendlyName(desc_1.Monitor) };
				if (result.IsError())
				{
					LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get monitor name : '{}'.", result.ErrorValue());
				}
				else
				{
					this->OutputUserFriendlyName = result.ValidValue();
				}
			}
			
			this->OutputDisplayRotation = DXGIRotationToMonitorRotation(desc_1.Rotation);
			return;
		}
		else
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_OUTPUT_DESC1 : '{}'.", Earendil::Windows::GetLastErrorCodeString());

		}
	}
	else
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get IDXGIOutput6 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}
#endif

	DXGI_OUTPUT_DESC desc{};
	if (SUCCEEDED(Output->GetDesc(&desc)))
	{
		this->OutputUniqueID = Earendil::Windows::WCharStrToString(desc.DeviceName);
		// If AttachedToDesktop is false, desc.DesktopCoordinates are undefined
		if (desc.AttachedToDesktop)
		{
			// See : https://learn.microsoft.com/en-us/windows/win32/gdi/window-coordinate-system
			// Windows coordinates increase left to right and top to bottom
			// This is cached but it will become invalid at runtime after WM_DISPLAYCHANGE is received
			this->OutputDesktopRect = DesktopRect{
				.MinCornerX = desc.DesktopCoordinates.left,
				.MinCornerY = desc.DesktopCoordinates.top,
				.MaxCornerX = desc.DesktopCoordinates.right,
				.MaxCornerY = desc.DesktopCoordinates.bottom
			};
			this->Active = true;
		}
		else
		{
			this->OutputDesktopRect = DesktopRect{ 0, 0, 0, 0 };
			this->Active = false;
		}
		// Cached windows monitor handle, will become invalid after WM_DISPLAYCHANGE is received
		// Can be nullptr if no monitor is connected to the GPU (headless rendering), disabled from the OS settings, or when using WARP or reference software rasterizer (the virtual output has no HMONITOR valid value)
		this->OutputMonitor = desc.Monitor;
		if (desc.Monitor != nullptr)
		{
			Earendil::Result<std::string, std::string> result{ Earendil::Windows::GetMonitorUserFriendlyName(desc.Monitor) };
			if (result.IsError())
			{
				LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get monitor name : '{}'.", result.ErrorValue());
			}
			else
			{
				this->OutputUserFriendlyName = result.ValidValue();
			}
		}
		this->OutputDisplayRotation = DXGIRotationToMonitorRotation(desc.Rotation);
		// Don't set SupportsMPOHardwareComposition, as it has already been reset to false at the beginning of the method
		// and could have been set by IDXGIOutput6 (if available but later call to GetDesc1 failed).
	}
	else
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_OUTPUT_DESC : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		this->OutputUserFriendlyName = "UNKNOWN OUTPUT";
	}
}

bool Earendil::D3D12GAL::DXGIOutputDevice::DXGIOutputSupportsHardwareMultiplaneOverlay() const
{
#if DXGI_MAX_VERSION >= 2
	ComPtr<IDXGIOutput2> output_2{ nullptr };
	if (SUCCEEDED(Output->QueryInterface(IID_PPV_ARGS(output_2.GetAddressOf()))))
	{
		// SupportsOverlays : Checks whether the output supports multiplane overlays (MPO) at all
		return output_2->SupportsOverlays();
	}
	else
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get IDXGIOutput2 in order to call SupportsOverlays : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}
#endif
	return false;
}

bool Earendil::D3D12GAL::DXGIOutputDevice::IsHDRDisplaySupported(HDRStandard HDRMode) const
{
	ASSERT_N_EQUAL(Output, nullptr);

	// We can assume that SDR support is always true
	if (!IsHDRStandardHDR(HDRMode))
	{
		return true;
	}

	IDisplayManagementService::ContextCompatibilityType context{
		.GraphicsDevice = GraphicsDevice,
		.OutputDevice = this
	};

	// First query the IDisplayManagementService
	// TODO : this will be common to several implementations, in the future move to base class or create helper methods
	std::vector<IDisplayManagementService*> display_management{ ServiceRegistry::GetInstance().GetCompatibleImplementations<IDisplayManagementService>(context) };
	if (display_management.empty())
	{
		LOG_DEBUG(DXGIConstants::DXGI_LOGGER, "No compatible IDisplayManagementService implementation found for graphics device '{}' on output '{}'.", GraphicsDevice.GetDeviceName(), GetName());
	}

	const MonitorHandle monitor_handle{ GetConnectedMonitorHandle() };
	if (monitor_handle)
	{
		for (IDisplayManagementService *const service : display_management)
		{
			ASSERT_N_EQUAL(service, nullptr);
			return service->GetHDRMonitorSupport(monitor_handle, HDRMode) == HDRStandardMonitorSupport::SUPPORTED;
		}
	}
	else
	{
		LOG_WARN(DXGIConstants::DXGI_LOGGER, "Output '{}' doesn't have a valid MonitorHandle, skipping IDisplayManagementService query for HDR support.", GetName());
	}

	// Then query current DXGI output color space and capabilities

#if DXGI_MAX_VERSION >= 6
	// Why isn't this cached in InitializeOutputProperties ?
	// Because the display's color space can change at runtime :
	// - Based on OS HDR settings
	// - Vendor specific GPU app settings (like NVidia Control Panel or AMD Radeon Software)
	// - The display's OSD menu to update the color space or toggle HDR on or off
	ComPtr<IDXGIOutput6> output_6{ nullptr };
	if (SUCCEEDED(Output->QueryInterface(IID_PPV_ARGS(output_6.GetAddressOf()))))
	{

		DXGI_OUTPUT_DESC1 desc_1{};
		if (SUCCEEDED(output_6->GetDesc1(&desc_1)))
		{
			// DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020 is HDR10 with PQ EOTF
			// DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P2020 is scRGB
			const bool is_hdr{ desc_1.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020 || desc_1.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P2020 };
			

			// We know that HDRMode is HDR and not SDR (checked in early return above)
			if (!is_hdr)
			{
				return false;
			}

			switch (HDRMode)
			{
			case Earendil::Graphics::HDRStandard::SDR:
			case Earendil::Graphics::HDRStandard::HDR10:
			case Earendil::Graphics::HDRStandard::HDR10_RAW_PASSTHROUGH:
			case Earendil::Graphics::HDRStandard::HDR10_PLUS_GAMING:
				return true;
			default:
				return false;
			}
		}
	}
	else
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get IDXGIOutput6 in order get DXGI_OUTPUT_DESC1 HDR support : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}
#endif

	// TODO : query Windows, check for AdvancedColorKind HDR if HDRStandard::ANY_HDR (maybe for HDR10 since we know we are on Windows), or IsAdvancedColorKindAvailable(AdvancedColorKind::HighDynamicRange)

	// Otherwise, return false by default
	return false;
}

std::vector<HDRStandard> Earendil::D3D12GAL::DXGIOutputDevice::GetSupportedHDRStandards() const
{
	ASSERT_N_EQUAL(Output, nullptr);

	IDisplayManagementService::ContextCompatibilityType context{
		.GraphicsDevice = GraphicsDevice,
		.OutputDevice = this
	};

	// First query the IDisplayManagementService
	std::vector<IDisplayManagementService*> display_management{ ServiceRegistry::GetInstance().GetCompatibleImplementations<IDisplayManagementService>(context) };
	if (display_management.empty())
	{
		LOG_DEBUG(DXGIConstants::DXGI_LOGGER, "No compatible IDisplayManagementService implementation found for graphics device '{}' on output '{}'.", GraphicsDevice.GetDeviceName(), GetName());
	}

	const MonitorHandle monitor_handle{ GetConnectedMonitorHandle() };
	if (monitor_handle)
	{
		for (IDisplayManagementService *const service : display_management)
		{
			ASSERT_N_EQUAL(service, nullptr);
			return service->GetAllSupportedHDRStandardsOnMonitor(monitor_handle);
		}
	}
	else
	{
		LOG_WARN(DXGIConstants::DXGI_LOGGER, "Output '{}' doesn't have a valid MonitorHandle, skipping IDisplayManagementService query for HDR support.", GetName());
	}

	// Then query current DXGI output color space and capabilities

#if DXGI_MAX_VERSION >= 6
	// Why isn't this cached in InitializeOutputProperties ?
	// Because the display's color space can change at runtime :
	// - Based on OS HDR settings
	// - Vendor specific GPU app settings (like NVidia Control Panel or AMD Radeon Software)
	// - The display's OSD menu to update the color space or toggle HDR on or off
	ComPtr<IDXGIOutput6> output_6{ nullptr };
	if (SUCCEEDED(Output->QueryInterface(IID_PPV_ARGS(output_6.GetAddressOf()))))
	{
		DXGI_OUTPUT_DESC1 desc_1{};
		if (SUCCEEDED(output_6->GetDesc1(&desc_1)))
		{
			// DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020 is HDR10 with PQ EOTF
			// DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P2020 is scRGB
			const bool is_hdr{ desc_1.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020 || desc_1.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P2020 };
			if (is_hdr)
			{
				// Ignore Dolby Vision and FreeSync HDR, on return SDR and known D3D HDR10 support
				return std::vector<HDRStandard>{ HDRStandard::SDR, HDRStandard::HDR10, HDRStandard::HDR10_RAW_PASSTHROUGH, HDRStandard::HDR10_PLUS_GAMING };
			}
			else
			{
				return std::vector<HDRStandard>{ HDRStandard::SDR };
			}
		}
	}
	else
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get IDXGIOutput6 in order get DXGI_OUTPUT_DESC1 HDR support : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}
#endif

	// Alternatively, return all allowed HDR standards on Windows :
	// return std::vector<HDRStandard>(Earendil::Windows::WINDOWS_SUPPORTED_HDR_STANDARDS.cbegin(), Earendil::Windows::WINDOWS_SUPPORTED_HDR_STANDARDS.cend());
	return std::vector<HDRStandard>{ HDRStandard::SDR };
}

void Earendil::D3D12GAL::DXGIOutputDevice::SetDisplayColorimetry(const DisplayColorProperties &Properties)
{
	UNREACHEABLE();
}

std::vector<DisplayMode> DXGIOutputDevice::GetAllSupportedDisplayModes(ResourceFormat Format) const
{
	ASSERT_N_EQUAL(Output, nullptr);
	ASSERT(Format.IsValid());

	// Before calling GetDisplayModeList, ensure that monitor is valid and AttachedToDesktop (= Active) is true
	// Equivalent : if (GetConnectedMonitorHandle() == nullptr || !IsCurrentlyActive())
	if (!CanDisplay())
	{
		LOG_WARN(DXGIConstants::DXGI_LOGGER, "Tried to get supported display modes list on output '{}' that is not connected to an active monitor.", GetName());
		return {};
	}

	Earendil::Result<DXGI_FORMAT, std::string> dxgi_format{ ResourceFormatToDXGI_FORMAT(Format) };
	if (dxgi_format.IsError())
	{
		// LOG_ERROR(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_FORMAT for format {} with value type {} : '{}'. Unsupported format ?", fmt::underlying(Format.FormatLayout), fmt::underlying(Format.ValueType), dxgi_format.ErrorValue());
		return {};
	}

	// See : https://learn.microsoft.com/fr-fr/windows/win32/direct3ddxgi/dxgi-enum-modes
	// Stereo not supported in this project
	const ::UINT modes_query_flags{ DXGI_ENUM_MODES_INTERLACED | DXGI_ENUM_MODES_SCALING };

#if DXGI_MAX_VERSION >= 2
	ComPtr<IDXGIOutput1> dxgi_output_1{ nullptr };
	if (SUCCEEDED(Output->QueryInterface(IID_PPV_ARGS(dxgi_output_1.GetAddressOf()))))
	{
		::UINT num_modes{ 0 };

		std::vector<DXGI_MODE_DESC1> mode_desc_1_vector{};

		// First, get mode count
		if (FAILED(dxgi_output_1->GetDisplayModeList1(dxgi_format.ValidValue(), modes_query_flags, &num_modes, nullptr)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not call IDXGIOutput1::GetDisplayModeList1 to get display mode count : '{}'.", Earendil::Windows::GetLastErrorCodeString());
			return {};
		}

		if (num_modes == 0)
		{
			// Unsupported format
			return {};
		}

		mode_desc_1_vector.resize(static_cast<std::size_t>(num_modes));

		if (SUCCEEDED(dxgi_output_1->GetDisplayModeList1(dxgi_format.ValidValue(), modes_query_flags, &num_modes, mode_desc_1_vector.data())))
		{
			ASSERT_N_EQUAL(mode_desc_1_vector.empty(), true);
			std::vector<DisplayMode> display_modes(num_modes);
			for (::UINT i{ 0 }; i < num_modes; ++i)
			{
				display_modes.push_back(std::move(DXGI_MODE_DESC1ToDisplayMode(mode_desc_1_vector[i])));
			}
			return display_modes;
		}
		else
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not call IDXGIOutput1::GetDisplayModeList1 to get display mode values (count : {}) : '{}'.", num_modes, Earendil::Windows::GetLastErrorCodeString());
			return {};
		}

	}
#endif
	
	::UINT num_modes{ 0 };

	std::vector<DXGI_MODE_DESC> mode_desc_vector{};

	// First, get mode count
	if (FAILED(Output->GetDisplayModeList(dxgi_format.ValidValue(), modes_query_flags, &num_modes, nullptr)))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not call IDXGIOutput::GetDisplayModeList to get display mode count : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return {};
	}

	if (num_modes == 0)
	{
		// Unsupported format
		return {};
	}

	mode_desc_vector.resize(static_cast<std::size_t>(num_modes));

	if (SUCCEEDED(Output->GetDisplayModeList(dxgi_format.ValidValue(), modes_query_flags, &num_modes, mode_desc_vector.data())))
	{
		ASSERT_N_EQUAL(mode_desc_vector.empty(), true);
		std::vector<DisplayMode> display_modes(num_modes);
		for (::UINT i{ 0 }; i < num_modes; ++i)
		{
			display_modes.push_back(std::move(DXGI_MODE_DESCToDisplayMode(mode_desc_vector[i])));
		}
		return display_modes;
	}
	else
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not call IDXGIOutput::GetDisplayModeList to get display mode values (count : {}) : '{}'.", num_modes, Earendil::Windows::GetLastErrorCodeString());
		return {};
	}
}

Earendil::Result<DisplayMode, std::string> DXGIOutputDevice::GetMatchingSupportedMode(const DisplayMode& Mode) const
{
	ASSERT_N_EQUAL(Output, nullptr);

	D3D12GALService *const instance{ D3D12GALService::GetInstance() };
	ASSERT_N_EQUAL(instance, nullptr);

	// D3D requires UNORM formats
	if (Mode.Format.ValueType != instance->GetBestSupportedSwapchainFormatValue())
	{
		return Earendil::Error<std::string>("D3D12 only supports UNORM resource format value for display.");
	}

#if DXGI_MAX_VERSION >= 2
	const DXGI_MODE_DESC1 desc_1{ DisplayModeToDXGI_MODE_DESC1(Mode) };

	::ComPtr<IDXGIOutput1> dxgi_output_1{ nullptr };
	if (FAILED(Output->QueryInterface(IID_PPV_ARGS(dxgi_output_1.GetAddressOf()))))
	{
		return Earendil::Error<std::string>(std::format("Could not get IDXGIOutput1's desc on output {} : '{}'.", GetName(), Earendil::Windows::GetLastErrorCodeString()));
	}

	DXGI_MODE_DESC1 closest_mode_1{};
	if (FAILED(dxgi_output_1->FindClosestMatchingMode1(&desc_1, &closest_mode_1, nullptr)))
	{
		return Earendil::Error<std::string>(std::format("Could not get closest display mode using FindClosestMatchingMode1 on output {} : '{}'.", GetName(), Earendil::Windows::GetLastErrorCodeString()));
	}
	return Earendil::Valid<DisplayMode>(DXGI_MODE_DESC1ToDisplayMode(closest_mode_1));
#endif

	// https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_2/nf-dxgi1_2-idxgioutput1-findclosestmatchingmode1
	// If either Width or Height is 0, both must be 0 to indicate unspecified
	// RefreshRateRational can be 0/0 to indicate unspecified
	
	const DXGI_MODE_DESC desc{ DisplayModeToDXGI_MODE_DESC(Mode) };

	DXGI_MODE_DESC closest_mode{};
	if (FAILED(Output->FindClosestMatchingMode(&desc, &closest_mode, nullptr)))
	{
		return Earendil::Error<std::string>(std::format("Could not get closest display mode using FindClosestMatchingMode on output {} : '{}'.", GetName(), Earendil::Windows::GetLastErrorCodeString()));
	}
	return Earendil::Valid<DisplayMode>(DXGI_MODE_DESCToDisplayMode(closest_mode));
}

Earendil::Result<Earendil::Graphics::DisplayMode, std::string> DXGIOutputDevice::GetBestSupportedDisplayMode(ResourceFormat Format) const
{
	ASSERT_N_EQUAL(Output, nullptr);

	const std::vector<DisplayMode> supported_display_modes{ GetAllSupportedDisplayModes(Format) };
	if (supported_display_modes.empty())
	{
		return Earendil::Error<std::string>("No supported display modes found.");
	}

	DisplayMode best_display_mode{};
	bool initialized = false;

	for (const DisplayMode& mode : supported_display_modes)
	{
		// Don't check for IsResolutionValid, as we allow Width == 0 and Height == 0 resolutions
		if (mode.Width > best_display_mode.Width && mode.Height > best_display_mode.Height)
		{
			best_display_mode = mode;
			initialized = true;
		}

		const bool better_refresh_rate{ !best_display_mode.IsRefreshRateValid()
			|| (mode.IsRefreshRateValid() && mode.GetRefreshRateRatio() > best_display_mode.GetRefreshRateRatio()) };

		if (mode.Width >= best_display_mode.Width && mode.Height >= best_display_mode.Height && better_refresh_rate)
		{
			best_display_mode = mode;
			initialized = true;
		}
	}

	if (initialized)
	{
		return Earendil::Valid<DisplayMode>(best_display_mode);
	}


	return Earendil::Error<std::string>("Best DisplayMode not found.");
}

Earendil::Result<DisplayColorProperties, std::string> DXGIOutputDevice::GetDisplayColorimetry() const
{
	ASSERT_N_EQUAL(Output, nullptr);

	IDisplayManagementService::ContextCompatibilityType context{ 
		.GraphicsDevice=GraphicsDevice,
		.OutputDevice=this
	};

	// First query the IDisplayManagementService
	// TODO : this will be common to several implementations, in the future move to base class or create helper methods
	std::vector<IDisplayManagementService*> display_management{ ServiceRegistry::GetInstance().GetCompatibleImplementations<IDisplayManagementService>(context) };
	if (display_management.empty())
	{
		LOG_DEBUG(DXGIConstants::DXGI_LOGGER, "No compatible IDisplayManagementService implementation found for graphics device '{}' on output '{}'.", GraphicsDevice.GetDeviceName(), GetName());
	}

	const MonitorHandle monitor_handle{ GetConnectedMonitorHandle() };
	if (monitor_handle)
	{
		for (IDisplayManagementService *const service : display_management)
		{
			ASSERT_N_EQUAL(service, nullptr);
			Earendil::Result<DisplayColorProperties, std::string> color_properties{ service->GetCurrentColorimetry(monitor_handle) };
			if (color_properties.IsValid())
			{
				return color_properties;
			}
			else
			{
				LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "An IDisplayManagementService implementation failed to get display color properties for output '{}' : '{}'.", GetName(), color_properties.ErrorValue());
				continue;
			}
		}
	}
	else
	{
		LOG_WARN(DXGIConstants::DXGI_LOGGER, "Output '{}' doesn't have a valid MonitorHandle, skipping IDisplayManagementService query for display color properties.", GetName());
	}

	// Preferred way : IDXGIOutput6::GetDesc1
#if DXGI_MAX_VERSION >= 6
	::ComPtr<IDXGIOutput6> output_6{ nullptr };
	if (SUCCEEDED(Output->QueryInterface(IID_PPV_ARGS(output_6.GetAddressOf()))))
	{
		DXGI_OUTPUT_DESC1 desc_1{};
		if (FAILED(output_6->GetDesc1(&desc_1)))
		{
			return Earendil::Error<std::string>(std::format("Could not get IDXGIOutput6's desc on output {} : '{}'.", GetName(), Earendil::Windows::GetLastErrorCodeString()));
		}

		std::optional<ColorSpace> color_space{ DXGI_COLOR_SPACE_TYPEToColorSpace(desc_1.ColorSpace) };

		DisplayColorProperties properties{};
		// Color model can be inferred using : GetColorSpaceProperties(color_space.value()).UnderlyingColorModel;
		// GetColorSpaceProperties is a free standing constexpr function that comes from ColorSpace.h
		properties.DisplayKnownColorSpace = color_space;
		properties.BitsPerChannel = desc_1.BitsPerColor;
		const ColorGamut gamut{
			.RedPrimary = CIExyPoint(desc_1.RedPrimary),
			.GreenPrimary = CIExyPoint(desc_1.GreenPrimary),
			.BluePrimary = CIExyPoint(desc_1.BluePrimary),
			.WhitePoint = CIExyPoint(desc_1.WhitePoint)
		};
		properties.Gamut = gamut;
		properties.MinLuminanceNits = desc_1.MinLuminance;
		properties.MaxLuminanceNits = desc_1.MaxLuminance;
		properties.MaxFALLNits = desc_1.MaxFullFrameLuminance;
		properties.HDRMode = DXGI_COLOR_SPACE_TYPEIsHDR(desc_1.ColorSpace) ? HDRStandard::ANY_HDR : HDRStandard::SDR;
		// properties.WideColorGamutEnabled = DXGI_COLOR_SPACE_TYPEIsWCG_Any(desc_1.ColorSpace);
		return Earendil::Valid<DisplayColorProperties>{properties};
	}
#endif

	// Fallback to Color_Windows.h
	
	// Can be nullptr if no monitor is connected to the GPU (headless rendering), disabled from the OS settings, or when using WARP or reference software rasterizer (the virtual output has no HMONITOR valid value)
	if (monitor_handle)
	{
		return Earendil::Windows::GetDisplayColorProperties(monitor_handle);
	}
	else
	{
		return Earendil::Windows::GetDisplayColorProperties(GetName());
	}
}

bool DXGIOutputDevice::IsCurrentlyInHDRMode() const
{
	ASSERT_N_EQUAL(Output, nullptr);

	Earendil::Result<DisplayColorProperties, std::string> result{ GetDisplayColorimetry() };
	if (result.IsError())
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "%s", result.ErrorValue());
		return false;
	}
	const DisplayColorProperties color_properties{ result.ValidValue() };
	return IsHDRStandardHDR(color_properties.HDRMode.value_or(HDRStandard::SDR));
}

bool DXGIOutputDevice::IsCurrentlyActive() const
{
	ASSERT_N_EQUAL(Output, nullptr);
	ASSERT(OutputDesktopRect.GetArea() > 0);
	return Active;
}

ComPtr<IDXGIOutput> DXGIOutputDevice::GetDXGIOutput() const
{
	ASSERT_N_EQUAL(Output, nullptr);
	return Output;
}

std::optional<DesktopRect> DXGIOutputDevice::GetDesktopRect() const
{
	ASSERT_N_EQUAL(Output, nullptr);
	if (IsCurrentlyActive())
	{
		ASSERT(OutputDesktopRect.GetArea() > 0);
		return OutputDesktopRect;
	}
	else
	{
		return std::nullopt;
	}
}

bool DXGIOutputDevice::SupportsHardwareMultiplaneOverlayComposition(std::optional<ResourceFormat> QueryFormat) const
{
	ASSERT_N_EQUAL(Output, nullptr);

	// If no query parameters provided, return generic/coarse hardware MPO composition support
	if (!QueryFormat.has_value())
	{
		return SupportsMPOHardwareComposition;
	}

#if DXGI_MAX_VERSION >= 3
	ComPtr<IDXGIOutput3> output_3{ nullptr };
	if (SUCCEEDED(Output->QueryInterface(IID_PPV_ARGS(output_3.GetAddressOf()))))
	{
		// SupportsOverlays : Checks whether the output supports multiplane overlays (MPO) at all
		// CheckOverlaySupport : Checks whether the output supports MPO (and scaling) for a specific format
		// - DXGI_OVERLAY_SUPPORT_FLAG_DIRECT : MPO is supported for this format, 1:1 display resolution
		// - DXGI_OVERLAY_SUPPORT_FLAG_SCALING : MPO is supported for this format, with scaling/stretching if resolutions not matching
		const ResourceFormat queried_format{ QueryFormat.value() };
		const Earendil::Result<DXGI_FORMAT, std::string> dxgi_format{ ResourceFormatToDXGI_FORMAT(queried_format) };
		if (dxgi_format.IsError())
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, dxgi_format.ErrorValue());
		}

		const D3D12GALService* const instance{ D3D12GALService::GetInstance() };
		ASSERT_N_EQUAL(instance, nullptr);
		::ComPtr<ID3D12Device> d3d12_device{ instance->GetD3D12LogicalDevice() };

		// DXGI_OVERLAY_SUPPORT_FLAG
		UINT overlay_flags{ 0u };
		if (FAILED(output_3->CheckOverlaySupport(dxgi_format.ValidValue(), d3d12_device.Get(), &overlay_flags)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, Earendil::Windows::GetLastErrorCodeString());
		}
		// Any flag set, ignore whether DIRECT or SCALING or both
		return overlay_flags > 0;
	}
	else
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, Earendil::Windows::GetLastErrorCodeString());
	}
#endif


/*#if DXGI_MAX_VERSION >= 4
	::ComPtr<IDXGIOutput4> dxgi_output_4{ nullptr };
	if (SUCCEEDED(Output->QueryInterface(IID_PPV_ARGS(dxgi_output_4.GetAddressOf()))))
	{
		Earendil::Result<DXGI_FORMAT, std::string> result{ ResourceFormatToDXGI_FORMAT(QueryFormat.value()) };
		if (result.IsError())
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, result.ErrorValue());
		}
		else
		{
			dxgi_output_4->CheckOverlayColorSpaceSupport(result.ValidValue(), DXGI_COLOR_SPACE_TYPE::DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709);
		}
	}
#endif*/

	return SupportsMPOHardwareComposition;
}

void DXGIOutputDevice::WaitForVBlank() const
{
	ASSERT_N_EQUAL(Output, nullptr);
	// TODO : in the future, use https://learn.microsoft.com/en-us/windows/win32/directcomp/compositor-clock/compositor-clock
	if (FAILED(Output->WaitForVBlank()))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not wait for vblank on output {} : '{}'.", GetName(), Earendil::Windows::GetLastErrorCodeString());
	}
}

std::string DXGIOutputDevice::GetName() const
{
	return OutputUserFriendlyName;
}

std::string DXGIOutputDevice::GetUniqueId() const
{
	return OutputUniqueID;
}

MonitorHandle DXGIOutputDevice::GetConnectedMonitorHandle() const
{
	// Can be nullptr if no monitor is connected to the GPU (headless rendering), disabled from the OS settings, or when using WARP or reference software rasterizer (the virtual output has no HMONITOR valid value)
	return OutputMonitor;
}

MonitorRotation DXGIOutputDevice::GetMonitorRotation() const
{
	return OutputDisplayRotation;
}

MonitorRotation Earendil::D3D12GAL::DXGIRotationToMonitorRotation(DXGI_MODE_ROTATION DXGIRotation)
{
	switch (DXGIRotation)
	{
	case DXGI_MODE_ROTATION_ROTATE90:
		return MonitorRotation::ROTATION_90_DEG_CLOCKWISE;
	case DXGI_MODE_ROTATION_ROTATE180:
		return MonitorRotation::ROTATION_180_DEG_CLOCKWISE;
	case DXGI_MODE_ROTATION_ROTATE270:
		return MonitorRotation::ROTATION_270_DEG_CLOCKWISE;
	case DXGI_MODE_ROTATION_IDENTITY:
	case DXGI_MODE_ROTATION_UNSPECIFIED:
	default:
		return MonitorRotation::ROTATION_IDENTITY;
	}
}
