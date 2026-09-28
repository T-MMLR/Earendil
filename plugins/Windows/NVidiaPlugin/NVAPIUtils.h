#pragma once

#ifndef EARENDIL_PLUGINS_NVIDIA_NVAPI_UTILS_H
#define EARENDIL_PLUGINS_NVIDIA_NVAPI_UTILS_H

#include <graphics/DisplayMode.h> // HDRStandard, MonitorHandle, DisplayTonemappingSide
#include <graphics/display/EDID.h> // EDIDSource
#include <graphics/ColorSpace.h> // ColorSpace, ColorModel
#include <common/Asserts.h> // UNREACHEABLE
#include <common/Result.h> // Result, EmptyResult

#include <string> // std::string
#include <vector> // std::vector
#include <optional> // std::optional

#include <nvapi.h> // NV_HDR_MODE, NV_DISPLAY_OUTPUT_MODE, NvU32, NV_BPC, NvDisplayHandle

namespace Earendil::NVidia
{

	constexpr inline const char *const NVIDIA_LOGGER{ "LogNVidia" };

	/**
	 * @brief The scaling factor for HDR10 metadata gamut values (inside the ::NV_HDR_COLOR_DATA::mastering_display_data struct).
	 * RGB primaries and white point are expressed in CIE xy color space, encoded in uint16 values, scaled by this factor (50000).
	 * 
	 * See : https://developer.download.nvidia.com/assets/gameworks/downloads/secure/GDC18_Slides/HDR_GDC2018.pdf
	 */
	constexpr inline float HDR10_META_DATA_CHROMATICITY_SCALE{ 50'000.0f };
	constexpr inline float HDR10_META_DATA_CHROMATICITY_INVERSE_SCALE{ 1.0f / HDR10_META_DATA_CHROMATICITY_SCALE };
	/**
	 * @brief The scaling factor for HDR10 metadata luminance min values.
	 * 
	 * Encoded in uint16 values, scaled by this factor (10000), amps uint16 ranges [0 ; 50000] to [0 ; 1]
	 * 
	 * See : NV_HDR_COLOR_DATA::mastering_display_data::min_display_mastering_luminance [1.0 ; 6.5535] nits
	 * See : NV_HDR_METADATA::min_display_mastering_luminance [0.0 ; 6.5535] nits
	 * See : NV_HDR_CAPABILITIES::display_data::desired_content_min_luminance [1.0 ; 6.5535] nits
	 * 
	 * See : https://developer.download.nvidia.com/assets/gameworks/downloads/secure/GDC18_Slides/HDR_GDC2018.pdf
	 */
	constexpr inline float HDR10_META_DATA_LUMINANCE_SCALE{ 10'000.0f };
	constexpr inline float HDR10_META_DATA_LUMINANCE_INVERSE_SCALE{ 1.0f / HDR10_META_DATA_LUMINANCE_SCALE };

	[[nodiscard]] constexpr ::NV_HDR_MODE HDRStandardToNVAPI(Earendil::Graphics::HDRStandard Mode) noexcept
	{
		using Earendil::Graphics::HDRStandard;
		switch (Mode)
		{
			case HDRStandard::SDR:
				return ::NV_HDR_MODE::NV_HDR_MODE_OFF;
			case HDRStandard::HDR10:
			case HDRStandard::ANY_HDR: // The best supported HDR standard is HDR10
				return ::NV_HDR_MODE::NV_HDR_MODE_UHDA;
			case HDRStandard::HDR10_RAW_PASSTHROUGH:
				return ::NV_HDR_MODE::NV_HDR_MODE_UHDA_PASSTHROUGH;
			case HDRStandard::DOLBY_VISION:
				return ::NV_HDR_MODE::NV_HDR_MODE_DOLBY_VISION;
			// Freesync HDR is unsupported on NVidia (freesync a.k.a. adaptive sync is supported however)
			// HDR10+ and HDR10+ Gaming are unsupported on NVidia and Windows, we can only test for hardware availability
			default:
				UNREACHEABLE();
				return ::NV_HDR_MODE::NV_HDR_MODE_OFF;
		}
	}

	[[nodiscard]] constexpr Earendil::Graphics::HDRStandard NVAPIToHDRStandard(::NV_HDR_MODE Mode) noexcept
	{
		using Earendil::Graphics::HDRStandard;

		switch (Mode)
		{
		case ::NV_HDR_MODE::NV_HDR_MODE_OFF:
		// Obsolete NVAPI enum ::NV_HDR_MODE::NV_HDR_MODE_SDR:
			return HDRStandard::SDR;
		case ::NV_HDR_MODE::NV_HDR_MODE_UHDA:
			return HDRStandard::HDR10;
		case ::NV_HDR_MODE::NV_HDR_MODE_UHDA_PASSTHROUGH:
			return HDRStandard::HDR10_RAW_PASSTHROUGH;
		case ::NV_HDR_MODE::NV_HDR_MODE_DOLBY_VISION:
			return HDRStandard::DOLBY_VISION;
		default:
			UNREACHEABLE();
			return HDRStandard::SDR;
		}
	}

	[[nodiscard]] constexpr bool IsHDRModeAllowedByNVAPI(Earendil::Graphics::HDRStandard Mode) noexcept
	{
		using Earendil::Graphics::HDRStandard;
		switch (Mode)
		{
		case HDRStandard::SDR:
		case HDRStandard::HDR10:
		case HDRStandard::HDR10_RAW_PASSTHROUGH:
		case HDRStandard::ANY_HDR:
		case HDRStandard::HDR10_PLUS_GAMING:
			return true;

			// HDR10+ is unsupported on NVidia and Windows, we can only test for hardware availability
		case HDRStandard::HDR10_PLUS:
			// DolbyVision is supported by NVidia but not by Windows, what to do ?
		case HDRStandard::DOLBY_VISION:
			// Freesync HDR is unsupported on NVidia (freesync a.k.a. adaptive sync is supported however)
		case HDRStandard::FREESYNC_HDR:
		default:
			return false;
		}
	}

	[[nodiscard]] constexpr ::NV_DISPLAY_OUTPUT_MODE HDRStandardToNV_DISPLAY_OUTPUT_MODE(Earendil::Graphics::HDRStandard Mode)
	{
		using Earendil::Graphics::HDRStandard;

		switch (Mode)
		{
		case HDRStandard::SDR:
			return ::NV_DISPLAY_OUTPUT_MODE::NV_DISPLAY_OUTPUT_MODE_SDR;
		case HDRStandard::HDR10:
		case HDRStandard::HDR10_RAW_PASSTHROUGH:
		case HDRStandard::ANY_HDR:
			return ::NV_DISPLAY_OUTPUT_MODE::NV_DISPLAY_OUTPUT_MODE_HDR10;
		case HDRStandard::HDR10_PLUS_GAMING:
			return ::NV_DISPLAY_OUTPUT_MODE::NV_DISPLAY_OUTPUT_MODE_HDR10PLUS_GAMING;

		default:
			UNREACHEABLE();
			return ::NV_DISPLAY_OUTPUT_MODE::NV_DISPLAY_OUTPUT_MODE_SDR;
		}
	}

	[[nodiscard]] constexpr Earendil::Graphics::HDRStandard NV_DISPLAY_OUTPUT_MODEToHDRStandard(::NV_DISPLAY_OUTPUT_MODE Mode)
	{
		using Earendil::Graphics::HDRStandard;

		switch (Mode)
		{
		case ::NV_DISPLAY_OUTPUT_MODE::NV_DISPLAY_OUTPUT_MODE_SDR:
			return HDRStandard::SDR;
		case ::NV_DISPLAY_OUTPUT_MODE::NV_DISPLAY_OUTPUT_MODE_HDR10:
			return HDRStandard::HDR10;
		case ::NV_DISPLAY_OUTPUT_MODE::NV_DISPLAY_OUTPUT_MODE_HDR10PLUS_GAMING:
			return HDRStandard::HDR10_PLUS_GAMING;
		default:
			UNREACHEABLE();
			return HDRStandard::SDR;
		}
	}

	[[nodiscard]] constexpr ::NV_EDID_FLAG EDIDSourceToEDID_FLAG(Earendil::Graphics::EDIDSource Source)
	{
		using Earendil::Graphics::EDIDSource;
		switch (Source)
		{
		case EDIDSource::EDID_RAW_MONITOR:
			return ::NV_EDID_FLAG::NV_EDID_FLAG_HW;
		case EDIDSource::EDID_GRAPHICS_DRIVER:
			return ::NV_EDID_FLAG::NV_EDID_FLAG_COOKED;
		case EDIDSource::EDID_USER_SOFTWARE:
			return ::NV_EDID_FLAG::NV_EDID_FLAG_FORCED;
		case EDIDSource::EDID_OS:
			return ::NV_EDID_FLAG::NV_EDID_FLAG_INF;
		default:
			UNREACHEABLE();
			return ::NV_EDID_FLAG::NV_EDID_FLAG_DEFAULT;
		}
		return ::NV_EDID_FLAG::NV_EDID_FLAG_DEFAULT;
	}

	[[nodiscard]] constexpr Earendil::Graphics::EDIDSource EDID_FLAGToEDIDSource(::NV_EDID_FLAG Flag)
	{
		using Earendil::Graphics::EDIDSource;
		switch (Flag)
		{
			// Ambiguity here
		case ::NV_EDID_FLAG::NV_EDID_FLAG_RAW:
			return EDIDSource::EDID_RAW_MONITOR;
		case ::NV_EDID_FLAG::NV_EDID_FLAG_COOKED:
			return EDIDSource::EDID_GRAPHICS_DRIVER;
		case ::NV_EDID_FLAG::NV_EDID_FLAG_FORCED:
			return EDIDSource::EDID_USER_SOFTWARE;
		case ::NV_EDID_FLAG::NV_EDID_FLAG_INF:
			return EDIDSource::EDID_OS;
		case ::NV_EDID_FLAG::NV_EDID_FLAG_HW:
			return EDIDSource::EDID_RAW_MONITOR;
		default:
			UNREACHEABLE();
			return EDIDSource::EDID_GRAPHICS_DRIVER;
		}
		return EDIDSource::EDID_GRAPHICS_DRIVER;
	}

	[[nodiscard]] constexpr std::uint32_t NVAPIToBitsPerChannel(::NV_BPC BitsPerChannel) noexcept
	{
		// TODO : how to handle ::NV_BPC::NV_BPC_DEFAULT
		switch (BitsPerChannel)
		{
		case ::NV_BPC::NV_BPC_6:
			return 6u;
		case ::NV_BPC::NV_BPC_8:
			return 8u;
		case ::NV_BPC::NV_BPC_10:
			return 10u;
		case ::NV_BPC::NV_BPC_12:
			return 12u;
		case ::NV_BPC::NV_BPC_16:
			return 16u;
		default:
			UNREACHEABLE();
			return 0;
		}
	}

	[[nodiscard]] constexpr ::NV_BPC BitsPerChannelToNVAPI(std::uint32_t BitsPerChannel) noexcept
	{
		// TODO : how to handle ::NV_BPC::NV_BPC_DEFAULT
		switch (BitsPerChannel)
		{
		case 6u:
			return ::NV_BPC::NV_BPC_6;
		case 8u:
			return ::NV_BPC::NV_BPC_8;
		case 10u:
			return ::NV_BPC::NV_BPC_10;
		case 12u:
			return ::NV_BPC::NV_BPC_12;
		case 16u:
			return ::NV_BPC::NV_BPC_16;
		default:
			UNREACHEABLE();
			return ::NV_BPC::NV_BPC_8;
		}
	}

	[[nodiscard]] constexpr ::NV_BPC NV_BPCForHDRStandard(Earendil::Graphics::HDRStandard Mode) noexcept
	{
		using Earendil::Graphics::HDRStandard;

		switch (Mode)
		{
		case HDRStandard::SDR:
			return ::NV_BPC::NV_BPC_8;
		case HDRStandard::HDR10:
		case HDRStandard::HDR10_RAW_PASSTHROUGH:
		case HDRStandard::HDR10_PLUS:
		case HDRStandard::HDR10_PLUS_GAMING:
		case HDRStandard::FREESYNC_HDR:
		case HDRStandard::ANY_HDR:
			return ::NV_BPC::NV_BPC_10;
		case HDRStandard::DOLBY_VISION:
			return ::NV_BPC::NV_BPC_12;
		default:
			UNREACHEABLE();
			return ::NV_BPC::NV_BPC_8;
		}
	}

	[[nodiscard]] constexpr ::NV_COLOR_FORMAT ColorModelToNV_COLOR_FORMAT(Earendil::Graphics::ColorModel Model) noexcept
	{
		using Earendil::Graphics::ColorModel;
		switch (Model)
		{
		case ColorModel::RGB:
			return ::NV_COLOR_FORMAT::NV_COLOR_FORMAT_RGB;
		case ColorModel::YUV_420:
			return ::NV_COLOR_FORMAT::NV_COLOR_FORMAT_YUV420;
		case ColorModel::YUV_422:
			return ::NV_COLOR_FORMAT::NV_COLOR_FORMAT_YUV422;
		case ColorModel::YUV_444:
			return ::NV_COLOR_FORMAT::NV_COLOR_FORMAT_YUV444;
		// TODO : add support for YCbCr and YCoCg
		default:
			UNREACHEABLE();
			return ::NV_COLOR_FORMAT::NV_COLOR_FORMAT_AUTO;
		}
	}

	[[nodiscard]] constexpr Earendil::Graphics::DisplayTonemappingSide NV_HDR_TONEMAPPING_METHODToDisplayTonemappingSide(::NV_HDR_TONEMAPPING_METHOD Method) noexcept
	{
		using Earendil::Graphics::DisplayTonemappingSide;
		switch (Method)
		{
		case ::NV_HDR_TONEMAPPING_METHOD::NV_HDR_TONEMAPPING_APP:
			return DisplayTonemappingSide::MANUAL_APP;
		case ::NV_HDR_TONEMAPPING_METHOD::NV_HDR_TONEMAPPING_GPU:
			return DisplayTonemappingSide::AUTOMATIC_GPU;
		default:
			UNREACHEABLE();
			return DisplayTonemappingSide::MANUAL_APP;
		}
	}

	[[nodiscard]] constexpr ::NV_HDR_TONEMAPPING_METHOD DisplayTonemappingSideToNV_HDR_TONEMAPPING_METHOD(Earendil::Graphics::DisplayTonemappingSide Side) noexcept
	{
		using Earendil::Graphics::DisplayTonemappingSide;
		switch (Side)
		{
		case DisplayTonemappingSide::MANUAL_APP:
			return ::NV_HDR_TONEMAPPING_METHOD::NV_HDR_TONEMAPPING_APP;
		case DisplayTonemappingSide::AUTOMATIC_GPU:
			return ::NV_HDR_TONEMAPPING_METHOD::NV_HDR_TONEMAPPING_GPU;
		default:
			UNREACHEABLE();
			return ::NV_HDR_TONEMAPPING_METHOD::NV_HDR_TONEMAPPING_APP;
		}
	}

	[[nodiscard]] constexpr Earendil::Graphics::ColorSpace NV_COLOR_COLORIMETRYToColorSpace(::NV_COLOR_COLORIMETRY Colorimetry) noexcept
	{
		using Earendil::Graphics::ColorSpace;
		switch (Colorimetry)
		{
		case ::NV_COLOR_COLORIMETRY_RGB:
			return ColorSpace::SRGB;
		case ::NV_COLOR_COLORIMETRY_BT2020RGB:
			return ColorSpace::HDR10_REC_2020;
		default:
			// Not implemented
			UNREACHEABLE();
			return ColorSpace::NUM;
		}
	}

	/**
	 * 
	 * @param Space 
	 * @return The color primaries for the color space.
	 */
	[[nodiscard]] constexpr ::NV_COLORSPACE_TYPE ColorSpaceToNV_COLORSPACE_TYPE(Earendil::Graphics::ColorSpace Space) noexcept
	{
		using Earendil::Graphics::ColorSpace;
		switch (Space)
		{
		case ColorSpace::SRGB:
		case ColorSpace::YCBCR:
			return ::NV_COLORSPACE_TYPE::NV_COLORSPACE_sRGB; // Rec.709 primaries, gamma 2.2 : DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709
		case ColorSpace::SCRGB:
			return ::NV_COLORSPACE_TYPE::NV_COLORSPACE_xRGB; // Rec.709 primaries, gamma 1.0 FP16 linear == DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709
		case ColorSpace::SRGB_REC_2020:
		case ColorSpace::HDR10_REC_2020:
			return ::NV_COLORSPACE_TYPE::NV_COLORSPACE_REC2100; // WCG Rec.2100 (Rec.2020 primaries) DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020
		default:
			// DCI_P3 not supported by NVAPI ::NV_COLORSPACE_TYPE
			UNREACHEABLE();
			return ::NV_COLORSPACE_TYPE::NV_COLORSPACE_sRGB;
		}
	}

	Earendil::Result<::NvU32, std::string> GetNVAPIDisplayIDFromMonitorHandle(Earendil::Graphics::MonitorHandle Monitor) noexcept;
	bool CanNVAPIAccessMonitor(Earendil::Graphics::MonitorHandle Monitor) noexcept;
	Earendil::Result<std::string, std::string> GetMonitorNameFromNVAPIDisplayHandle(::NvDisplayHandle DisplayHandle) noexcept;
	std::vector<::NvU32> GetNVAPIDisplayIDs() noexcept;
	/**
	 * @brief This check whether the NVIDIA GPU can access the primary display.
	 * If not, this usually indicates a non-MUX laptop (traditional Optimus configuration).
	 * @return 
	 */
	bool IsRunningOnNonMUXLaptop() noexcept;

	Earendil::Result<Earendil::Graphics::DisplayTonemappingSide, std::string> GetDisplayTonemappingSide(::NvU32 DisplayID) noexcept;
	Earendil::Result<Earendil::Graphics::DisplayTonemappingSide, std::string> GetDisplayTonemappingSide(Earendil::Graphics::MonitorHandle Monitor) noexcept;
	Earendil::EmptyResult<std::string> SetDisplayTonemappingSide(::NvU32 DisplayID, Earendil::Graphics::DisplayTonemappingSide Side) noexcept;
	Earendil::EmptyResult<std::string> SetDisplayTonemappingSide(Earendil::Graphics::MonitorHandle Monitor, Earendil::Graphics::DisplayTonemappingSide Side) noexcept;
	Earendil::Result<Earendil::Graphics::HDRStandard, std::string> GetSystemHDRSettingEnabled(::NvU32 DisplayID) noexcept;
	Earendil::EmptyResult<std::string> SetSystemHDRSettingEnabled(::NvU32 DisplayID, Earendil::Graphics::HDRStandard NewHDRMode) noexcept;

	std::optional<Earendil::Graphics::ResourceFormat> GetBestResourceFormatForNV_HDR_MODE(::NV_HDR_MODE Mode) noexcept;
}

#endif // EARENDIL_PLUGINS_NVIDIA_NVAPI_UTILS_H