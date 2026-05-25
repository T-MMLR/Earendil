#include "NVAPIUtils.h"

#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_ERROR_BREAK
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
	::NvU32 nv_display_id{};
	if (NvAPI_Status status{ NvAPI_DISP_GetDisplayIdByDisplayName(info.szDevice, &nv_display_id) }; status != NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = NvAPI_GetErrorMessage(status, error_message);
		return Earendil::Error<std::string>(std::format("Failed to call NvAPI_DISP_GetDisplayIdByDisplayName on monitor {:p}. Error : '{}'.", Monitor, error_message));
	}

	return Earendil::Valid<::NvU32>(nv_display_id);
}
