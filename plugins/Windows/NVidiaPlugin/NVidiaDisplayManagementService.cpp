#include "NVidiaDisplayManagementService.h"

#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/Logger.h> // LOG_ERROR_BREAK, LOG_WARN
#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT_EQUAL
#include <graphics/IGraphicsDevice.h> // IGraphicsDevice
#include <graphics/Color_Windows.h> // GetDisplayColorProperties, IsHDRStandardAllowedOnWindows
#include "NVAPIUtils.h" // IsHDRModeAllowedByNVAPI, HDRStandardToNVAPI, GetNVAPIDisplayIDFromMonitorHandle, NVAPIToHDRStandard, NVAPIBitsPerChannel, HDR10_META_DATA_INVERSE_SCALE, EDIDSourceToEDID_FLAG, EDID_FLAGToEDIDSource, HDRStandardToNV_DISPLAY_OUTPUT_MODE, GetDisplayTonemappingSide, SetDisplayTonemappingSide, NV_COLOR_COLORIMETRYToColorSpace, GetBestResourceFormatForNV_HDR_MODE, ColorSpaceToNV_COLORSPACE_TYPE
#include "NVidia.h" // NVIDIA_LOGGER

#include <format> // std::format
#include <utility> // std::move

#include <nvapi.h> // NV_HDR_COLOR_DATA, NV_HDR_COLOR_DATA_VER, NV_STATIC_METADATA_TYPE_1, NV_HDR_CMD_SET, NvAPI_DISP_GetEdidData

using namespace Earendil::Graphics;
using namespace Earendil::NVidia;

bool NVidiaDisplayManagementService::CanAccessMonitor(Earendil::Graphics::MonitorHandle Monitor) const
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	if (!Monitor)
	{
		return false;
	}

	return CanNVAPIAccessMonitor(Monitor);
}

Earendil::Result<Earendil::Graphics::EDIDRawData, std::string> Earendil::Graphics::NVidiaDisplayManagementService::GetEDID(Earendil::Graphics::MonitorHandle Monitor, std::optional<Earendil::Graphics::EDIDSource> QueriedSource) const
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	Earendil::Result<::NvU32, std::string> result{ GetNVAPIDisplayIDFromMonitorHandle(Monitor) };
	if (result.IsError())
	{
		return Earendil::Error<std::string>(result.ErrorValue());
	}

	const ::NvU32 nv_display_id{ result.ValidValue() };

	::NV_EDID_DATA edid_data
	{
		.version = NV_EDID_DATA_VER,
		.pEDID = nullptr, // First call : set to nullptr to only query size
		.sizeOfEDID = 0, // First call, set to 0 to query NV_EDID_FLAG type
	};

	// If query wanted, set flag to a specific value, otherwise use DEFAULT which is what the driver is currently using
	// The function NvAPI_DISP_GetEdidData should write to this variable the actual source.
	::NV_EDID_FLAG flag{ QueriedSource.has_value() ? EDIDSourceToEDID_FLAG(QueriedSource.value()) : ::NV_EDID_FLAG::NV_EDID_FLAG_DEFAULT};
	
	if (::NvAPI_Status status{ ::NvAPI_DISP_GetEdidData(nv_display_id, &edid_data, &flag) }; status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = ::NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(std::format("Failed to get EDID size with NvAPI_DISP_GetEdidData. Error : '{}'.", error_message));
	}

	ASSERT(edid_data.sizeOfEDID > 0u);

	std::vector<std::byte> edid_buffer{ edid_data.sizeOfEDID, std::byte(0) };

	edid_data.pEDID = reinterpret_cast<::NvU8*>(edid_buffer.data());

	if (::NvAPI_Status status{ ::NvAPI_DISP_GetEdidData(nv_display_id, &edid_data, &flag) }; status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = ::NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(std::format("Failed to get EDID data (size : {}) with NvAPI_DISP_GetEdidData. Error : '{}'.", edid_buffer.size(), error_message));
	}

	return Earendil::Valid<EDIDRawData>(EDIDRawData
		{
			.RawData = std::move(edid_buffer),
			.Source = QueriedSource.value_or(EDIDSource::EDID_RAW_MONITOR) // TODO : fix for DEFAULT EDID_FLAGToEDIDSource(flag)
		});
}

bool NVidiaDisplayManagementService::IsHDRStandardAllowedOnPlatform(HDRStandard Mode) const
{
	// TODO : add specific check based on OS settings and display configuration
	return IsHDRModeAllowedByNVAPI(Mode) && Earendil::Windows::IsHDRStandardAllowedOnWindows(Mode);
}

Earendil::EmptyResult<std::string> NVidiaDisplayManagementService::SetSystemHDREnabled(MonitorHandle Monitor, HDRStandard Mode) const
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	// Early return checks
	if (!IsHDRStandardAllowedOnPlatform(Mode))
	{
		return Earendil::Error<std::string>("Unsupported HDR standard.");
	}

	Earendil::Result<::NvU32, std::string> result{ GetNVAPIDisplayIDFromMonitorHandle(Monitor) };
	if (result.IsError())
	{
		return Earendil::Error<std::string>(result.ErrorValue());
	}

	const ::NvU32 nv_display_id{ result.ValidValue() };

	Earendil::EmptyResult<std::string> hdr_setting_result{ SetSystemHDRSettingEnabled(nv_display_id, Mode) };

	if (hdr_setting_result.IsError())
	{
		return Earendil::Error<std::string>(hdr_setting_result.ErrorValue());
	}

	return {};
}

Earendil::Result<HDRStandard, std::string> Earendil::Graphics::NVidiaDisplayManagementService::GetSystemHDREnabled(MonitorHandle Monitor) const
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	Earendil::Result<::NvU32, std::string> result{ GetNVAPIDisplayIDFromMonitorHandle(Monitor) };
	if (result.IsError())
	{
		return Earendil::Error<std::string>(result.ErrorValue());
	}

	const ::NvU32 nv_display_id{ result.ValidValue() };

	Earendil::Result<Earendil::Graphics::HDRStandard, std::string> hdr_setting_result{ GetSystemHDRSettingEnabled(nv_display_id) };

	if (hdr_setting_result.IsError())
	{
		return Earendil::Error<std::string>(hdr_setting_result.ErrorValue());
	}

	const HDRStandard hdr_mode{ hdr_setting_result.ValidValue() };

	if (!IsHDRStandardAllowedOnPlatform(hdr_mode))
	{
		return Earendil::Error<std::string>("Unsupported HDR standard.");
	}

	return Earendil::Valid<HDRStandard>(hdr_mode);
}

HDRStandardMonitorSupport NVidiaDisplayManagementService::GetHDRMonitorSupport(MonitorHandle Monitor, HDRStandard Mode) const
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	// Early return checks
	if (!IsHDRStandardAllowedOnPlatform(Mode))
	{
		return HDRStandardMonitorSupport::UNSUPPORTED_BY_OS;
	}

	// Query whether Windows allows HDR (any standard) at OS level
	Earendil::Result<Earendil::Graphics::HDRStandardMonitorSupport, std::string> result_windows{ Earendil::Windows::GetAnyHDRSupportOnWindows(Monitor) };
	if (result_windows.IsError())
	{
		LOG_ERROR_BREAK(::NVidia::NVIDIA_LOGGER, "{}", result_windows.ErrorValue());
		return HDRStandardMonitorSupport::UNSUPPORTED_MONITOR;
	}
	else if (result_windows.ValidValue() != HDRStandardMonitorSupport::SUPPORTED)
	{
		return result_windows.ValidValue();
	}

	// Get NVAPI display ID from platform agnostic monitor handle
	Earendil::Result<::NvU32, std::string> result{ GetNVAPIDisplayIDFromMonitorHandle(Monitor) };
	if (result.IsError())
	{
		LOG_ERROR_BREAK(::NVidia::NVIDIA_LOGGER, "{}", result.ErrorValue());
		return HDRStandardMonitorSupport::UNSUPPORTED_MONITOR;
	}

	const ::NvU32 nv_display_id{ result.ValidValue() };

	::NV_HDR_CAPABILITIES capabilities{};
	capabilities.version = NV_HDR_CAPABILITIES_VER;

	// isST2084EotfSupported will be set if ST 2084 EOTF (PQ) is supported (HDR10) : NV_HDR_MODE_UHDA. In NVidia terminology : UHDA HDR = HDR10. This is the typical Windows HDR10 HDR.
	// isTraditionalHdrGammaSupported will be set if HDMI2.0 basic HDR with gamma is supported, before HDR10 standard, ignore
	// isTraditionalSdrGammaSupported will be set if HDMI2.0 basic SDR with gamma 2.2/2.4 is supported (usually true)
	// isEdrSupported will be set if Extended Dynamic Range (range above SDR but not full HDR10). Like P3 or WCG SDR.
	// isDolbyVisionSupported will be set if DolbyVision is supported
	// isHdr10PlusSupported will be set if HDR10+ is supported
	// isHdr10PlusGamingSupported will be set if HDR10+ Gaming is supported

	// NvAPI_Disp_GetHdrCapabilities queries HDR display hardware support, independently of whether it is turned off at OS level
	if (::NvAPI_Status status{ ::NvAPI_Disp_GetHdrCapabilities(nv_display_id, &capabilities) }; status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = ::NvAPI_GetErrorMessage(status, error_message);
		LOG_ERROR(::NVidia::NVIDIA_LOGGER, "Failed to call NvAPI_Disp_GetHdrCapabilities. Error : '{}'.", error_message);
		return HDRStandardMonitorSupport::UNSUPPORTED_MONITOR;
	}
	
	const bool supports_sdr{ capabilities.isTraditionalSdrGammaSupported > 0 };
	const bool supports_hdr10{ capabilities.isST2084EotfSupported > 0 };
	const bool supports_hdr10_plus{ capabilities.isHdr10PlusSupported > 0 };
	const bool supports_hdr10_plus_gaming{ capabilities.isHdr10PlusGamingSupported > 0 };
	const bool supports_dolby_vision{ capabilities.isDolbyVisionSupported > 0 };
	const bool supports_wcg{ capabilities.isEdrSupported && capabilities.isTraditionalSdrGammaSupported > 0 };


	bool supported{ false };
	switch (Mode)
	{
	case HDRStandard::SDR:
		supported = supports_sdr;
		break;
	case HDRStandard::HDR10:
		supported = supports_hdr10;
		break;
	case HDRStandard::HDR10_PLUS:
		supported = supports_hdr10_plus;
		break;
	case HDRStandard::HDR10_PLUS_GAMING:
		supported = supports_hdr10_plus_gaming;
		break;
	case HDRStandard::DOLBY_VISION:
		supported = supports_dolby_vision;
		break;
	default:
		supported = false;
		break;
	}

	return supported ? HDRStandardMonitorSupport::SUPPORTED : HDRStandardMonitorSupport::UNSUPPORTED_MONITOR;
}

std::vector<HDRStandard> NVidiaDisplayManagementService::GetAllSupportedHDRStandardsOnMonitor(MonitorHandle Monitor) const
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	std::vector<HDRStandard> supported{};

	for (std::size_t i{ 0 }; i < static_cast<std::size_t>(HDRStandard::ANY_HDR); ++i)
	{
		const HDRStandard hdr_standard{ static_cast<HDRStandard>(i) };
		if (GetHDRMonitorSupport(Monitor, hdr_standard) == HDRStandardMonitorSupport::SUPPORTED)
		{
			supported.push_back(hdr_standard);
		}

	}

	return supported;
}

Earendil::Result<HDRStandard, std::string> Earendil::Graphics::NVidiaDisplayManagementService::SetDisplayColorimetry(MonitorHandle Monitor, const Earendil::Graphics::DisplayColorProperties &ColorProperties)
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	Earendil::Result<::NvU32, std::string> result{ GetNVAPIDisplayIDFromMonitorHandle(Monitor) };
	if (result.IsError())
	{
		return Earendil::Error<std::string>(result.ErrorValue());
	}

	const ::NvU32 nv_display_id{ result.ValidValue() };

	::NV_HDR_COLOR_DATA current_hdr_settings{};
	// Mandatory
	current_hdr_settings.version = NV_HDR_COLOR_DATA_VER;
	current_hdr_settings.cmd = NV_HDR_CMD_GET;

	if (::NvAPI_Status status{ ::NvAPI_Disp_HdrColorControl(nv_display_id, &current_hdr_settings) }; status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = ::NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(std::format("NvAPI_Disp_HdrColorControl (GET) failed. Error : '{}'", error_message));
	}

	::NV_HDR_COLOR_DATA new_hdr_settings{};
	// Mandatory
	new_hdr_settings.version = NV_HDR_COLOR_DATA_VER;
	new_hdr_settings.cmd = NV_HDR_CMD_SET;


	new_hdr_settings.static_metadata_descriptor_id = NV_STATIC_METADATA_TYPE_1;

	if (ColorProperties.HDRMode.has_value())
	{
		const HDRStandard hdr_mode{ ColorProperties.HDRMode.value() };

		if (!IsHDRStandardAllowedOnPlatform(hdr_mode))
		{
			return Earendil::Error<std::string>(std::format("Tried to set unsupported HDRMode : {}. Keeping current mode.", fmt::underlying(hdr_mode)));
		}

		const ::NV_HDR_MODE nv_hdr_mode{ HDRStandardToNVAPI(hdr_mode) };
		LOG_INFO(::NVidia::NVIDIA_LOGGER, "Setting HDR mode to : {} (corresponding NVAPI mode {}).", fmt::underlying(hdr_mode), fmt::underlying(nv_hdr_mode));

		new_hdr_settings.hdrMode = nv_hdr_mode;
	}
	else
	{
		new_hdr_settings.hdrMode = current_hdr_settings.hdrMode;
	}

	if (ColorProperties.TonemappingSide.has_value())
	{
		SetDisplayTonemappingSide(nv_display_id, ColorProperties.TonemappingSide.value());
	}

	// See : https://github.com/Filoppi/Luma-Framework/blob/c74dcc049c2edda76bbad7383cc567ac2e66452a/Source/Core/utils/display.hpp#L136


	

	// Set new_hdr_settings.mastering_display_data

	// NvAPI_Disp_HdrColorControl is supported on Windows 10 and higher

	/*new_hdr_settings.hdrMode = nv_hdr_mode;

	new_hdr_settings.static_metadata_descriptor_id = NV_STATIC_METADATA_TYPE_1;

	NvAPI_Disp_HdrColorControl()*/

	// NvAPI_Disp_ColorControl
}


Earendil::Result<Earendil::Graphics::DisplayColorProperties, std::string> Earendil::Graphics::NVidiaDisplayManagementService::GetCurrentColorimetry(MonitorHandle Monitor) const
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	Earendil::Result<::NvU32, std::string> result{ GetNVAPIDisplayIDFromMonitorHandle(Monitor) };
	if (result.IsError())
	{
		return Earendil::Error<std::string>(result.ErrorValue());
	}

	const ::NvU32 nv_display_id{ result.ValidValue() };

	Earendil::Result<DisplayTonemappingSide, std::string> result_tonemapping{ GetDisplayTonemappingSide(nv_display_id) };
	if (result_tonemapping.IsError())
	{
		return Earendil::Error<std::string>(result_tonemapping.ErrorValue());
	}

	::NV_HDR_COLOR_DATA hdr_settings{};
	// Mandatory
	hdr_settings.version = NV_HDR_COLOR_DATA_VER;
	hdr_settings.cmd = NV_HDR_CMD_GET;

	if (::NvAPI_Status status{ ::NvAPI_Disp_HdrColorControl(nv_display_id, &hdr_settings) }; status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = ::NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(std::format("NvAPI_Disp_HdrColorControl (GET) failed. Error : '{}'", error_message));
	}

	// It seems like trying to access gamut or luminance information if hdr_settings.hdrMode is NV_HDR_MODE_OFF always returns 0
	if (hdr_settings.hdrMode == NV_HDR_MODE::NV_HDR_MODE_OFF)
	{ 
		// Use NvAPI_Disp_ColorControl
		return GetDisplayColorimetrySDR(nv_display_id);
	}

	

	// TODO : is this needed, querying metadata in SDR mode might be allowed
	if (hdr_settings.hdrMode == NV_HDR_MODE::NV_HDR_MODE_SDR)
	{
		return Earendil::Error<std::string>("Can not query HDR metadata when in SDR mode.");
	}

	// ::NV_HDR_COLOR_DATA::mastering_display_data contains gamut information, expressed in CIE xy color space, encoded as uint16 numbers :
	// (x0, y0) is the red primary
	// (x1, y1) is the green primary
	// (x2, y2) is the blue primary
	// (displayWhitePoint_x, displayWhitePoint_y) is the white point's chromaticity values
	// Since they are encoded as uint16, they are scaled by a factor of 50000 (HDR10 standard), defined as HDR10_META_DATA_SCALE in NVAPIUtils.h.
	// The inverse value can be multiplied to decode back to [0 ; 1] float.

	
	ColorGamut gamut
	{
		.RedPrimary = CIExyPoint{HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayPrimary_x0, HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayPrimary_y0},
		.GreenPrimary = CIExyPoint{HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayPrimary_x1, HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayPrimary_y1},
		.BluePrimary = CIExyPoint{HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayPrimary_x2, HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayPrimary_y2},
		.WhitePoint = CIExyPoint{HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayWhitePoint_x, HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayWhitePoint_y},
	};

	const HDRStandard hdr_mode{ NVAPIToHDRStandard(hdr_settings.hdrMode) };

	DisplayColorProperties color_properties
	{
		.DisplayKnownColorSpace = ColorSpace::DCI_P3,
		.BitsPerChannel = NVAPIToBitsPerChannel(hdr_settings.hdrBpc),
		.Gamut = gamut,
		.HDRMode = hdr_mode,
		// Divsion by 10000 is only needed for min luminance values 
		.MinLuminanceNits = HDR10_META_DATA_LUMINANCE_INVERSE_SCALE * hdr_settings.mastering_display_data.min_display_mastering_luminance,
		.MaxLuminanceNits = hdr_settings.mastering_display_data.max_display_mastering_luminance,
		// TODO : is this also needed for these fields
		.MaxCLLNits = hdr_settings.mastering_display_data.max_content_light_level,
		.MaxFALLNits = hdr_settings.mastering_display_data.max_frame_average_light_level,
		// .WhiteLevelLuminanceNits can not be set as no corresponding data is available in NVAPI
		// TODO : WCG ?
		.TonemappingSide = result_tonemapping.ValidValue()
	};

	return Earendil::Valid<DisplayColorProperties>(color_properties);
}

std::optional<ResourceFormat> NVidiaDisplayManagementService::GetBestResourceFormatForHDRMode(HDRStandard Mode) const
{
	::NV_HDR_MODE hdr_mode{ HDRStandardToNVAPI(Mode) };
	return GetBestResourceFormatForNV_HDR_MODE(hdr_mode);
}

Earendil::Result<HDRStandard, std::string> Earendil::Graphics::NVidiaDisplayManagementService::SetHDRDisplayMode(MonitorHandle Monitor, HDRStandard HDRMode)
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	// TODO : first test for HDR standard support as we can't get a valid ::NV_DISPLAY_OUTPUT_MODE from an unsupported HDRStandard


	Earendil::Result<::NvU32, std::string> result{ GetNVAPIDisplayIDFromMonitorHandle(Monitor) };
	if (result.IsError())
	{
		return Earendil::Error<std::string>(result.ErrorValue());
	}

	const ::NvU32 nv_display_id{ result.ValidValue() };

#if defined(EARENDIL_DEBUG)
	{
		// Get current HDR mode, if the same, log a warning but continue
		Earendil::Result<HDRStandard, std::string> current_hdr_result{ GetCurrentHDRDisplayMode(Monitor) };
		if (current_hdr_result.IsError())
		{
			LOG_ERROR(::NVidia::NVIDIA_LOGGER, "Could not query HDR mode with GetCurrentHDRMode : '{}'.", current_hdr_result.ErrorValue());
		}
		if (current_hdr_result.ValidValue() == HDRMode)
		{
			LOG_WARN(::NVidia::NVIDIA_LOGGER, "Requested new HDR mode that is the same as current : '{}'.", fmt::underlying(HDRMode));
		}
	}
#endif
	::NV_DISPLAY_OUTPUT_MODE current_mode{};
	auto current_status{ ::NvAPI_Disp_GetOutputMode(nv_display_id, &current_mode) };

	::NV_DISPLAY_OUTPUT_MODE mode{ HDRStandardToNV_DISPLAY_OUTPUT_MODE(HDRMode) };
	// Sets the new output mode and if succeeds, returns the old one (both through the inout pointer)
	auto status{ ::NvAPI_Disp_SetOutputMode(nv_display_id, &mode) };

	::NV_DISPLAY_OUTPUT_MODE after_mode{};
	auto after_status{ ::NvAPI_Disp_GetOutputMode(nv_display_id, &after_mode) };

	// Use NvAPI_Disp_SetOutputMode to set OS HDR mode, overriding Windows ! Only one app at a time can do that, otherwise will return NVAPI_RESOURCE_IN_USE
	// Use NvAPI_Disp_SetSourceColorSpace
	// Use NvAPI_Disp_SetHdrToneMapping

	// And then : NvAPI_Disp_HdrColorControl
	// colorData.data.dynamicRange = NV_DYNAMIC_RANGE_AUTO;

	// Logic :
	return Earendil::Error<std::string>("Not implemented");
}

Earendil::Result<HDRStandard, std::string> NVidiaDisplayManagementService::GetCurrentHDRDisplayMode(MonitorHandle Monitor) const
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	Earendil::Result<::NvU32, std::string> result{ GetNVAPIDisplayIDFromMonitorHandle(Monitor) };
	if (result.IsError())
	{
		return Earendil::Error<std::string>(result.ErrorValue());
	}

	const ::NvU32 nv_display_id{ result.ValidValue() };

	return GetDisplayDynamicRange(nv_display_id);
}

bool NVidiaDisplayManagementService::IsContextCompatible_Internal(const ContextCompatibilityType& Context) const
{
	return Context.GraphicsDevice.GetKnownVendor() == GraphicsDeviceVendor::NVIDIA;
}

Earendil::Result<DisplayColorProperties, std::string> NVidiaDisplayManagementService::GetDisplayColorimetrySDR(::NvU32 DisplayID) const
{
	::NV_COLOR_DATA sdr_settings{};
	// Mandatory
	sdr_settings.version = NV_COLOR_DATA_VER;
	sdr_settings.size = sizeof(sdr_settings);
	sdr_settings.cmd = NV_COLOR_CMD_GET;

	if (::NvAPI_Status status{ ::NvAPI_Disp_ColorControl(DisplayID, &sdr_settings) }; status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = ::NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(std::format("NvAPI_Disp_ColorControl (GET) failed. Error : '{}'", error_message));
	}

	Earendil::Result<DisplayTonemappingSide, std::string> result_tonemapping{ GetDisplayTonemappingSide(DisplayID) };
	if (result_tonemapping.IsError())
	{
		return Earendil::Error<std::string>(result_tonemapping.ErrorValue());
	}

	DisplayColorProperties result{
		.DisplayKnownColorSpace = NV_COLOR_COLORIMETRYToColorSpace(static_cast<::NV_COLOR_COLORIMETRY>(sdr_settings.data.colorimetry)),
		.BitsPerChannel = NVAPIToBitsPerChannel(sdr_settings.data.bpc),
		.HDRMode = HDRStandard::SDR,
		.TonemappingSide = result_tonemapping.ValidValue()
	};

	return Earendil::Valid<DisplayColorProperties>(result);
}

Earendil::Result<DisplayColorProperties, std::string> NVidiaDisplayManagementService::SetDisplayColorimetrySDR(::NvU32 DisplayID, const DisplayColorProperties& NewColorProperties) const
{
	// TODO : too complicated, separate responsibilities, this should just handle calling NvAPI_Disp_ColorControl

	// Check that requested HDR standard is HDR, if provided
	if (NewColorProperties.HDRMode.has_value())
	{
		const HDRStandard new_hdr_mode{ NewColorProperties.HDRMode.value() };

		if (IsHDRStandardHDR(NewColorProperties.HDRMode.value()))
		{
			return Earendil::Error<std::string>(std::format("Tried to set HDR mode in SetDisplayColorimetrySDR, please request SDR or use SetDisplayColorimetryHDR."));
		}

		if (!IsHDRStandardAllowedOnPlatform(new_hdr_mode))
		{
			return Earendil::Error<std::string>(std::format("Tried to set unsupported new HDRMode : {}. Keeping current mode.", fmt::underlying(new_hdr_mode)));
		}
	}

	// Get current settings

	::NV_COLOR_DATA current_sdr_settings{};
	// Mandatory
	current_sdr_settings.version = NV_COLOR_DATA_VER;
	current_sdr_settings.size = sizeof(current_sdr_settings);
	current_sdr_settings.cmd = NV_COLOR_CMD_GET;

	if (::NvAPI_Status status{ ::NvAPI_Disp_ColorControl(DisplayID, &current_sdr_settings) }; status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = ::NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(std::format("NvAPI_Disp_ColorControl (GET) failed. Error : '{}'", error_message));
	}

	::NV_COLOR_DATA new_sdr_settings{};
	new_sdr_settings.version = NV_COLOR_DATA_VER;
	new_sdr_settings.size = sizeof(new_sdr_settings);
	new_sdr_settings.cmd = NV_COLOR_CMD_GET;

	// Query current HDR settings to see if HDR is enabled and needs to be disabled

	Earendil::Result<DisplayColorProperties, std::string> current_hdr{ GetDisplayColorimetryHDR(DisplayID) };
	if (current_hdr.IsError())
	{
		return Earendil::Error<std::string>(current_hdr.ErrorValue());
	}

	// If HDR is enabled, disable
	if (auto current_hdr_mode{ current_hdr.ValidValue().HDRMode }; current_hdr_mode.has_value() && IsHDRStandardHDR(current_hdr_mode.value()))
	{
		::NV_HDR_COLOR_DATA new_hdr_off_settings{};
		new_hdr_off_settings.version = NV_HDR_COLOR_DATA_VER;
		new_hdr_off_settings.cmd = NV_HDR_CMD_SET;

		if (NewColorProperties.HDRMode.has_value())
		{
			const HDRStandard new_hdr_mode{ NewColorProperties.HDRMode.value() };
			const ::NV_HDR_MODE nv_hdr_mode{ HDRStandardToNVAPI(new_hdr_mode) };
			new_hdr_off_settings.hdrMode = nv_hdr_mode;
			LOG_INFO(::NVidia::NVIDIA_LOGGER, "Setting explicit HDR mode to SDR : {} (corresponding NVAPI mode {}).", fmt::underlying(new_hdr_mode), fmt::underlying(nv_hdr_mode));
		}
		else
		{
			new_hdr_off_settings.hdrMode = ::NV_HDR_MODE::NV_HDR_MODE_OFF;
		}

		// Set new HDR mode to SDR
		if (::NvAPI_Status status{ ::NvAPI_Disp_HdrColorControl(DisplayID, &new_hdr_off_settings) }; status != ::NvAPI_Status::NVAPI_OK)
		{
			::NvAPI_ShortString error_message{};
			std::ignore = ::NvAPI_GetErrorMessage(status, error_message);
			return Earendil::Error<std::string>(std::format("NvAPI_Disp_HdrColorControl (SET) failed. Error : '{}'", error_message));
		}
	}




	// Set new_hdr_settings.mastering_display_data

	// NvAPI_Disp_HdrColorControl is supported on Windows 10 and higher

	/*new_hdr_settings.hdrMode = nv_hdr_mode;

	new_hdr_settings.static_metadata_descriptor_id = NV_STATIC_METADATA_TYPE_1;

	NvAPI_Disp_HdrColorControl()*/

	// NvAPI_Disp_ColorControl


	return Earendil::Error<std::string>("");
}

Earendil::Result<DisplayColorProperties, std::string> NVidiaDisplayManagementService::GetDisplayColorimetryHDR(::NvU32 DisplayID) const
{
	Earendil::Result<DisplayTonemappingSide, std::string> result_tonemapping{ GetDisplayTonemappingSide(DisplayID) };
	if (result_tonemapping.IsError())
	{
		return Earendil::Error<std::string>(result_tonemapping.ErrorValue());
	}

	::NV_HDR_COLOR_DATA hdr_settings{};
	// Mandatory
	hdr_settings.version = NV_HDR_COLOR_DATA_VER;
	hdr_settings.cmd = NV_HDR_CMD_GET;

	if (::NvAPI_Status status{ ::NvAPI_Disp_HdrColorControl(DisplayID, &hdr_settings) }; status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = ::NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(std::format("NvAPI_Disp_HdrColorControl (GET) failed. Error : '{}'", error_message));
	}

	// It seems like trying to access gamut or luminance information if hdr_settings.hdrMode is NV_HDR_MODE_OFF always returns 0
	// ::NV_HDR_MODE::NV_HDR_MODE_SDR is obsolete, we just check it here for safety but it shouldn't be returned by NVAPI
	if (hdr_settings.hdrMode == ::NV_HDR_MODE::NV_HDR_MODE_OFF || hdr_settings.hdrMode == ::NV_HDR_MODE::NV_HDR_MODE_SDR)
	{
		return Earendil::Error<std::string>("The queried display is currently in SDR (NV_HDR_MODE_OFF), please use GetDisplayColorimetrySDR instead.");
	}

	// ::NV_HDR_COLOR_DATA::mastering_display_data contains gamut information, expressed in CIE xy color space, encoded as uint16 numbers :
	// (x0, y0) is the red primary
	// (x1, y1) is the green primary
	// (x2, y2) is the blue primary
	// (displayWhitePoint_x, displayWhitePoint_y) is the white point's chromaticity values
	// Since they are encoded as uint16, they are scaled by a factor of 50000 (HDR10 standard), defined as HDR10_META_DATA_SCALE in NVAPIUtils.h.
	// The inverse value can be multiplied to decode back to [0 ; 1] float.


	ColorGamut gamut
	{
		.RedPrimary = CIExyPoint{HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayPrimary_x0, HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayPrimary_y0},
		.GreenPrimary = CIExyPoint{HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayPrimary_x1, HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayPrimary_y1},
		.BluePrimary = CIExyPoint{HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayPrimary_x2, HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayPrimary_y2},
		.WhitePoint = CIExyPoint{HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayWhitePoint_x, HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE * hdr_settings.mastering_display_data.displayWhitePoint_y},
	};

	const HDRStandard hdr_mode{ NVAPIToHDRStandard(hdr_settings.hdrMode) };
	// If the queried HDR mode is SDR, we should have been calling GetDisplayColorimetrySDR, this is already checked above
	ASSERT(IsHDRStandardHDR(hdr_mode));

	DisplayColorProperties color_properties
	{
		.DisplayKnownColorSpace = ColorSpace::DCI_P3,
		.BitsPerChannel = NVAPIToBitsPerChannel(hdr_settings.hdrBpc),
		.Gamut = gamut,
		.HDRMode = hdr_mode,
		// Divsion by 10000 is only needed for min luminance values 
		.MinLuminanceNits = HDR10_META_DATA_LUMINANCE_INVERSE_SCALE * hdr_settings.mastering_display_data.min_display_mastering_luminance,
		.MaxLuminanceNits = hdr_settings.mastering_display_data.max_display_mastering_luminance,
		// TODO : is this also needed for these fields
		.MaxCLLNits = hdr_settings.mastering_display_data.max_content_light_level,
		.MaxFALLNits = hdr_settings.mastering_display_data.max_frame_average_light_level,
		// .WhiteLevelLuminanceNits can not be set as no corresponding data is available in NVAPI
		// TODO : WCG ?
		.TonemappingSide = result_tonemapping.ValidValue()
	};

	return Earendil::Valid<DisplayColorProperties>(color_properties);
}

Earendil::Result<HDRStandard, std::string> NVidiaDisplayManagementService::SetDisplayColorimetryHDR(::NvU32 DisplayID, const DisplayColorProperties& NewColorProperties) const
{
	// Check that requested HDR standard is SDR, if provided
	if (NewColorProperties.HDRMode.has_value())
	{
		const HDRStandard new_hdr_mode{ NewColorProperties.HDRMode.value() };

		if (IsHDRStandardHDR(NewColorProperties.HDRMode.value()))
		{
			return Earendil::Error<std::string>(std::format("Tried to set SDR mode in SetDisplayColorimetryHDR, please request HDR or use SetDisplayColorimetrySDR."));
		}

		if (!IsHDRStandardAllowedOnPlatform(new_hdr_mode))
		{
			return Earendil::Error<std::string>(std::format("Tried to set unsupported new HDRMode : {}. Keeping current mode.", fmt::underlying(new_hdr_mode)));
		}
	}

	::NV_HDR_COLOR_DATA new_hdr_settings{};
	new_hdr_settings.version = NV_HDR_COLOR_DATA_VER;
	new_hdr_settings.cmd = NV_HDR_CMD_SET;
	new_hdr_settings.static_metadata_descriptor_id = NV_STATIC_METADATA_TYPE_1;

	// We don't support CESA/VESA (Studio/Full) ranges yet
	new_hdr_settings.hdrDynamicRange = ::NV_DYNAMIC_RANGE::NV_DYNAMIC_RANGE_AUTO;

	if (NewColorProperties.DisplayKnownColorSpace.has_value())
	{
		new_hdr_settings.hdrColorFormat = ColorModelToNV_COLOR_FORMAT(GetColorSpaceProperties(NewColorProperties.DisplayKnownColorSpace.value()).UnderlyingColorModel);
	}
	else
	{
		// Otherwise use default format
		new_hdr_settings.hdrColorFormat = ::NV_COLOR_FORMAT::NV_COLOR_FORMAT_AUTO;
	}


	Earendil::Result<Earendil::Graphics::HDRStandard, std::string> current_hdr_result{ GetDisplayDynamicRange(DisplayID) };
	const HDRStandard previous_hdr_mode{ current_hdr_result.IsValid() ? current_hdr_result.ValidValue() : HDRStandard::SDR };
	// Get current HDR mode, and keep if is HDR
	HDRStandard new_hdr_mode{ IsHDRStandardHDR(previous_hdr_mode) ? previous_hdr_mode : HDRStandard::ANY_HDR };

	if (NewColorProperties.HDRMode.has_value())
	{
		new_hdr_mode = NewColorProperties.HDRMode.value();

		if (!IsHDRStandardAllowedOnPlatform(new_hdr_mode))
		{
			return Earendil::Error<std::string>(std::format("Tried to set unsupported HDRMode : {}. Keeping current mode.", fmt::underlying(new_hdr_mode)));
		}
	}

	const ::NV_HDR_MODE nv_hdr_mode{ HDRStandardToNVAPI(new_hdr_mode) };
	new_hdr_settings.hdrMode = nv_hdr_mode;
	LOG_INFO(::NVidia::NVIDIA_LOGGER, "Setting HDR mode to : {} (corresponding NVAPI mode {}).", fmt::underlying(new_hdr_mode), fmt::underlying(nv_hdr_mode));

	// By default fallback to a BPC value corresponding to the default for this HDR mode
	new_hdr_settings.hdrBpc = BitsPerChannelToNVAPI(NewColorProperties.BitsPerChannel.value_or(NV_BPCForHDRStandard(new_hdr_mode)));
	
	if (NewColorProperties.Gamut.has_value() || NewColorProperties.DisplayKnownColorSpace.has_value())
	{
		ColorGamut new_gamut{ NewColorProperties.Gamut.value_or(GetColorSpaceProperties(NewColorProperties.DisplayKnownColorSpace.value()).TheoreticalGamut) };
		new_hdr_settings.mastering_display_data.displayPrimary_x0 = static_cast<::NvU16>(HDR10_META_DATA_CHROMATICITY_SCALE * new_gamut.RedPrimary.x);
		new_hdr_settings.mastering_display_data.displayPrimary_y0 = static_cast<::NvU16>(HDR10_META_DATA_CHROMATICITY_SCALE * new_gamut.RedPrimary.y);
		new_hdr_settings.mastering_display_data.displayPrimary_x1 = static_cast<::NvU16>(HDR10_META_DATA_CHROMATICITY_SCALE * new_gamut.GreenPrimary.x);
		new_hdr_settings.mastering_display_data.displayPrimary_y1 = static_cast<::NvU16>(HDR10_META_DATA_CHROMATICITY_SCALE * new_gamut.GreenPrimary.y);
		new_hdr_settings.mastering_display_data.displayPrimary_x2 = static_cast<::NvU16>(HDR10_META_DATA_CHROMATICITY_SCALE * new_gamut.BluePrimary.x);
		new_hdr_settings.mastering_display_data.displayPrimary_y2 = static_cast<::NvU16>(HDR10_META_DATA_CHROMATICITY_SCALE * new_gamut.BluePrimary.y);
		new_hdr_settings.mastering_display_data.displayWhitePoint_x = static_cast<::NvU16>(HDR10_META_DATA_CHROMATICITY_SCALE * new_gamut.WhitePoint.x);
		new_hdr_settings.mastering_display_data.displayWhitePoint_y = static_cast<::NvU16>(HDR10_META_DATA_CHROMATICITY_SCALE * new_gamut.WhitePoint.y);
	}

	if (NewColorProperties.MaxCLLNits.has_value())
	{
		new_hdr_settings.mastering_display_data.max_content_light_level = static_cast<::NvU16>(HDR10_META_DATA_LUMINANCE_SCALE * NewColorProperties.MaxCLLNits.value());
	}

	if (NewColorProperties.MaxFALLNits.has_value())
	{
		new_hdr_settings.mastering_display_data.max_frame_average_light_level = static_cast<::NvU16>(HDR10_META_DATA_LUMINANCE_SCALE * NewColorProperties.MaxFALLNits.value());
	}

	if (NewColorProperties.MaxLuminanceNits.has_value())
	{
		new_hdr_settings.mastering_display_data.max_display_mastering_luminance = static_cast<::NvU16>(HDR10_META_DATA_LUMINANCE_SCALE * NewColorProperties.MaxLuminanceNits.value());
	}

	if (NewColorProperties.MinLuminanceNits.has_value())
	{
		new_hdr_settings.mastering_display_data.min_display_mastering_luminance = static_cast<::NvU16>(HDR10_META_DATA_LUMINANCE_SCALE * NewColorProperties.MinLuminanceNits.value());
	}
	

	// Will also set HDR mode to HDR and set colorimetry data
	if (::NvAPI_Status status{ ::NvAPI_Disp_HdrColorControl(DisplayID, &new_hdr_settings) }; status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = ::NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(std::format("NvAPI_Disp_HdrColorControl (SET) failed. Error : '{}'", error_message));
	}

	SetDisplayTonemappingSide(DisplayID, NewColorProperties.TonemappingSide.value_or(DisplayTonemappingSide::MANUAL_APP));


	if (NewColorProperties.DisplayKnownColorSpace.has_value())
	{
		// Call NvAPI_Disp_SetSourceColorSpace
		if (::NvAPI_Status status{ NvAPI_Disp_SetSourceColorSpace(DisplayID, ColorSpaceToNV_COLORSPACE_TYPE(NewColorProperties.DisplayKnownColorSpace.value())) })
		{
			::NvAPI_ShortString error_message{};
			std::ignore = ::NvAPI_GetErrorMessage(status, error_message);
			return Earendil::Error<std::string>(std::format("NvAPI_Disp_SetSourceColorSpace failed. Error : '{}'", error_message));
		}

		if (NewColorProperties.TonemappingSide.has_value() && NewColorProperties.TonemappingSide.value() == DisplayTonemappingSide::AUTOMATIC_GPU)
		{
			// Setting the source (application output content) color space should only be useful when doing display-side tonemapping, so that the display (or GPU) knows what color space the application is using
			// IDXGISwapChain3::SetColorSpace1 seems better for most cases
			LOG_WARN(::NVidia::NVIDIA_LOGGER, "You are using automatic tonemapping on the GPU. This doesn't follow HGIG recommendations, but NvAPI_Disp_SetSourceColorSpace was called to best inform the GPU driver and display about the application's content color space.")
		}
	}

	return Earendil::Valid<HDRStandard>(previous_hdr_mode);
}

Earendil::Result<HDRStandard, std::string> NVidiaDisplayManagementService::GetDisplayDynamicRange(::NvU32 DisplayID) const
{
	::NV_HDR_COLOR_DATA hdr_settings{};
	hdr_settings.version = NV_HDR_COLOR_DATA_VER;
	hdr_settings.cmd = NV_HDR_CMD_GET;

	if (::NvAPI_Status status{ ::NvAPI_Disp_HdrColorControl(DisplayID, &hdr_settings) }; status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = ::NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(std::format("NvAPI_Disp_HdrColorControl (GET) failed. Error : '{}'", error_message));
	}

	const HDRStandard hdr_standard{ NVAPIToHDRStandard(hdr_settings.hdrMode) };

	if (!IsHDRModeAllowedByNVAPI(hdr_standard))
	{
		return Earendil::Error<std::string>("The found HDRStandard is not supported on NVAPI on Windows.");
	}

	return Earendil::Valid<HDRStandard>(hdr_standard);
}

Earendil::Result<HDRStandard, std::string> NVidiaDisplayManagementService::SetDisplayDynamicRange(::NvU32 DisplayID, const HDRStandard& DynamicRangeMode) const
{
	if (!IsHDRModeAllowedByNVAPI(DynamicRangeMode))
	{
		return Earendil::Error<std::string>("The requested HDRStandard is not supported on NVAPI on Windows.");
	}

	// First query currently used HDR standard of the display
	Earendil::Result<HDRStandard, std::string> current_hdr_standard_result{ GetDisplayDynamicRange(DisplayID) };
	
	if (current_hdr_standard_result.IsError())
	{
		return Earendil::Error<std::string>(current_hdr_standard_result.ErrorValue());
	}

	const HDRStandard current_hdr_standard{ current_hdr_standard_result.ValidValue() };

	ASSERT_DEBUG(current_hdr_standard != DynamicRangeMode);

	// Set new HDR standard
	::NV_HDR_COLOR_DATA hdr_settings{};
	hdr_settings.version = NV_HDR_COLOR_DATA_VER;
	hdr_settings.cmd = NV_HDR_CMD_SET;
	hdr_settings.hdrMode = HDRStandardToNVAPI(DynamicRangeMode);

	if (::NvAPI_Status status{ ::NvAPI_Disp_HdrColorControl(DisplayID, &hdr_settings) }; status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = ::NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(std::format("NvAPI_Disp_HdrColorControl (SET) failed. Error : '{}'", error_message));
	}

	return Earendil::Valid<HDRStandard>(current_hdr_standard);
}
