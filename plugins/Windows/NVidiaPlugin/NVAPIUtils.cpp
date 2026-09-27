#include "NVAPIUtils.h"

#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_ERROR_BREAK

#include <common/IncludeBeforeWindowsHeaders.h>

#include <common/Utils_Windows.h> // GetLastErrorCodeString, WCharStrToString

#include <format> // std::format

#include <winuser.h> // GetMonitorInfo, MONITORINFOEXW

using namespace Earendil::NVidia;

Earendil::Result<::NvU32, std::string> Earendil::NVidia::GetNVAPIDisplayIDFromMonitorHandle(Earendil::Graphics::MonitorHandle Monitor) noexcept
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	::MONITORINFOEX info{};
	info.cbSize = sizeof(info);

	if (!GetMonitorInfoA(static_cast<::HMONITOR>(Monitor), &info))
	{
		return Earendil::Error<std::string>(std::format("GetMonitorInfo failed : '{}'.", Earendil::Windows::GetLastErrorCodeString()));
	}

	// info.szDevice is the display path like "\\.\DISPLAY1\"
	// NVAPI expects names like \\DISPLAY1
	// See : https://archive.docs.nvidia.com/gameworks/content/gameworkslibrary/coresdk/nvapi/group__dispcontrol.html#ga5845ed3c1a568167d3ab658e667d7d11

	::NvU32 nv_display_id{};
	if (::NvAPI_Status status{ NvAPI_DISP_GetDisplayIdByDisplayName(info.szDevice, &nv_display_id) }; status != NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(std::format("Failed to call NvAPI_DISP_GetDisplayIdByDisplayName on monitor {:p}. Error : '{}'.", Monitor, error_message));
	}

	return Earendil::Valid<::NvU32>(nv_display_id);
}

bool Earendil::NVidia::CanNVAPIAccessMonitor(Earendil::Graphics::MonitorHandle Monitor) noexcept
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	::MONITORINFOEX info{};
	info.cbSize = sizeof(info);

	if (!GetMonitorInfoA(static_cast<::HMONITOR>(Monitor), &info))
	{
		return false;
	}

	std::string monitor_name{ info.szDevice };
	if (monitor_name.empty())
	{
		return false;
	}

	::NvDisplayHandle display_handle{ nullptr };
	::NvU32 id{ 0u };


	// NvAPI_EnumNvidiaDisplayHandle only lists the Monitors that are connected to the Nvidia GPU
	while (::NvAPI_EnumNvidiaDisplayHandle(id, &display_handle) == ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString name{};
		if (::NvAPI_GetAssociatedNvidiaDisplayName(display_handle, name) == ::NvAPI_Status::NVAPI_OK)
		{
			// Convert char* to std::string
			std::string other_display_name{ name };

			// Case-insensitive compare
			if (monitor_name == other_display_name)
			{
				return true; // NVIDIA owns this monitor
			}
		}

		id++;
	}

	return false;
}

Earendil::Result<std::string, std::string> Earendil::NVidia::GetMonitorNameFromNVAPIDisplayHandle(::NvDisplayHandle DisplayHandle) noexcept
{
	ASSERT_N_EQUAL(DisplayHandle, nullptr);

	::NvAPI_ShortString name{};
	if (::NvAPI_Status status{ NvAPI_GetAssociatedNvidiaDisplayName(DisplayHandle, name) }; status != NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(std::format("Failed to call NvAPI_GetAssociatedNvidiaDisplayName on NVAPI display handle {:p}. Error : '{}'.", static_cast<void*>(DisplayHandle), error_message));
	}
	return Earendil::Valid<std::string>(std::string(name));
}

std::vector<::NvU32> Earendil::NVidia::GetNVAPIDisplayIDs() noexcept
{
	std::vector<::NvU32> display_ids{};
	::NvDisplayHandle display_handle{ nullptr };
	::NvU32 id{ 0u };

	while (::NvAPI_EnumNvidiaDisplayHandle(id, &display_handle) == ::NvAPI_Status::NVAPI_OK)
	{
		/*::NvAPI_ShortString name{};
		if (::NvAPI_GetAssociatedNvidiaDisplayName(display_handle, name) == ::NvAPI_Status::NVAPI_OK)
		{
			// Use name
			
		}
		else
		{
			// Use display_handle
		}*/

		::NvU32 display_id{};
		if (::NvAPI_GetAssociatedDisplayOutputId(display_handle, &display_id) == ::NvAPI_Status::NVAPI_OK)
		{
			display_ids.push_back(display_id);
		}

		id++;
	}

	return display_ids;
}

bool Earendil::NVidia::IsRunningOnNonMUXLaptop() noexcept
{
	// See : https://devblogs.microsoft.com/oldnewthing/20070809-00/?p=25643

	// The point (0, 0) is the top left corner of the primary monitor. If not found, it will default to returning the primary monitor handle
	const ::HMONITOR primary_monitor{ ::MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY) };

	// This should not return nullptr as it should default to primary. The only possible case if is there is no primary monitor
	if (!primary_monitor)
	{
		LOG_ERROR_BREAK(NVIDIA_LOGGER, "No primary monitor to default to.");
		return false;
	}

	return CanNVAPIAccessMonitor(primary_monitor);
}

Earendil::Result<Earendil::Graphics::DisplayTonemappingSide, std::string> Earendil::NVidia::GetDisplayTonemappingSide(::NvU32 DisplayID) noexcept
{
	::NV_HDR_TONEMAPPING_METHOD tonemapping_method{};
	if (::NvAPI_Status status{ ::NvAPI_Disp_GetHdrToneMapping(DisplayID, &tonemapping_method) }; status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(error_message);
	}

	return Earendil::Valid<Earendil::Graphics::DisplayTonemappingSide>(NV_HDR_TONEMAPPING_METHODToDisplayTonemappingSide(tonemapping_method));
}

Earendil::Result<Earendil::Graphics::DisplayTonemappingSide, std::string> Earendil::NVidia::GetDisplayTonemappingSide(Earendil::Graphics::MonitorHandle Monitor) noexcept
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	Earendil::Result<::NvU32, std::string> result_display_id{ GetNVAPIDisplayIDFromMonitorHandle(Monitor) };

	if (result_display_id.IsError())
	{
		return Earendil::Error<std::string>(result_display_id.ErrorValue());
	}

	const ::NvU32 display_id{ result_display_id.ValidValue() };
	return GetDisplayTonemappingSide(display_id);
}

Earendil::EmptyResult<std::string> Earendil::NVidia::SetDisplayTonemappingSide(::NvU32 DisplayID, Earendil::Graphics::DisplayTonemappingSide Side) noexcept
{
	const ::NV_HDR_TONEMAPPING_METHOD tonemapping_method{ DisplayTonemappingSideToNV_HDR_TONEMAPPING_METHOD(Side) };

	if (::NvAPI_Status status{ ::NvAPI_Disp_SetHdrToneMapping(DisplayID, tonemapping_method) }; status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(error_message);
	}
	return {};
}

Earendil::EmptyResult<std::string> Earendil::NVidia::SetDisplayTonemappingSide(Earendil::Graphics::MonitorHandle Monitor, Earendil::Graphics::DisplayTonemappingSide Side) noexcept
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	Earendil::Result<::NvU32, std::string> result_display_id{ GetNVAPIDisplayIDFromMonitorHandle(Monitor) };

	if (result_display_id.IsError())
	{
		return Earendil::Error<std::string>(result_display_id.ErrorValue());
	}

	const ::NvU32 display_id{ result_display_id.ValidValue() };
	return SetDisplayTonemappingSide(display_id, Side);
}

Earendil::Result<Earendil::Graphics::HDRStandard, std::string> Earendil::NVidia::GetSystemHDRSettingEnabled(::NvU32 DisplayID) noexcept
{
	// Check if current mode is the same and new mode
	::NV_DISPLAY_OUTPUT_MODE current_mode{};
	if (NvAPI_Status current_status{ ::NvAPI_Disp_GetOutputMode(DisplayID, &current_mode) }; current_status != NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = ::NvAPI_GetErrorMessage(current_status, error_message);
		return Earendil::Error<std::string>(std::format("NvAPI_Disp_GetOutputMode failed. Error : '{}'", error_message));
	}

	return Earendil::Valid<Earendil::Graphics::HDRStandard>(NV_DISPLAY_OUTPUT_MODEToHDRStandard(current_mode));
}

Earendil::EmptyResult<std::string> Earendil::NVidia::SetSystemHDRSettingEnabled(::NvU32 DisplayID, Earendil::Graphics::HDRStandard NewHDRMode) noexcept
{
	::NV_DISPLAY_OUTPUT_MODE target_mode{ HDRStandardToNV_DISPLAY_OUTPUT_MODE(NewHDRMode) };

#if defined(EARENDIL_DEBUG)

	Earendil::Result<Earendil::Graphics::HDRStandard, std::string> current_mode_result{ GetSystemHDRSettingEnabled(DisplayID) };
	if (current_mode_result.IsError())
	{
		return Earendil::Error<std::string>(current_mode_result.ErrorValue());
	}
	
	if (current_mode_result.ValidValue() == NewHDRMode)
	{
		return Earendil::Error<std::string>("Tried to call to call SetSystemHDRSettingEnabled to set the same HDR standard that is currently active.");
	}

#endif


	// Sets the new output mode and if succeeds, returns the old one (both through the inout pointer)
	if (NvAPI_Status status{ ::NvAPI_Disp_SetOutputMode(DisplayID, &target_mode) }; status != NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = ::NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(std::format("NvAPI_Disp_SetOutputMode failed. Error : '{}'", error_message));
	}

	return {};
}

std::optional<Earendil::Graphics::ResourceFormat> Earendil::NVidia::GetBestResourceFormatForNV_HDR_MODE(::NV_HDR_MODE Mode) noexcept
{
	switch (Mode)
	{
		// TODO : set resource formats
	case ::NV_HDR_MODE::NV_HDR_MODE_OFF:
		return {};
	case ::NV_HDR_MODE::NV_HDR_MODE_UHDA:
		return {};
	case ::NV_HDR_MODE::NV_HDR_MODE_UHDA_PASSTHROUGH:
		return {};
	case ::NV_HDR_MODE::NV_HDR_MODE_DOLBY_VISION:
		return {};
	default:
		UNREACHEABLE();
		return {};
	}
}
