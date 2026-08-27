#include "Intel.h"

#include <common/GeneratedPlatformDefines.h> // EARENDIL_PLATFORM_WINDOWS
#include <common/Asserts.h> // ASSERT_EQUAL, ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_INFO, LOG_ERROR_BREAK

#include "IGCLUtils.h" // InitializeIGCL, DeinitializeIGCL, GetAllDevices, GetDeviceProperties


#if !defined(EARENDIL_PLATFORM_WINDOWS)
	#error "Intel IGCL is only compatible with Windows platforms. This plugin shouldn't be compiled on a non Windows platform."
#endif

// IGCL docs : https://intel.github.io/drivers.gpu.control-library/api.html

// NVAPI is statically linked against the plugin.
// Calling NvAPI_Initialize() must be called (before any other NVAPI function), which will load the nvapi.dll at runtime provided by the driver.

EARENDIL_PLUGIN_IMPLEMENTATION(Intel)

using namespace Earendil::Intel;

void Intel::OnLoad() noexcept
{
	ASSERT_EQUAL(IGCLAPIHandle, nullptr);

	LOG_INFO(::Intel::INTEL_LOGGER, "OnLoad called. Starting Intel plugin.");

	Earendil::Result<::ctl_api_handle_t, std::string> result{ InitializeIGCL() };
	
	// IGCL could not be loaded (no Intel GPU, outdated or missing drivers)
	if (result.IsError())
	{
		LOG_ERROR(::Intel::INTEL_LOGGER, "{}", result.ErrorValue());
		return;
	}

	IGCLAPIHandle = result.ValidValue();

	std::vector<::ctl_device_adapter_handle_t> devices{ GetAllDevices(IGCLAPIHandle) };
	if (devices.empty())
	{
		LOG_ERROR_BREAK(::Intel::INTEL_LOGGER, "No graphics device found by IGCL.");
		return;
	}

	for (::ctl_device_adapter_handle_t device : devices)
	{
		Earendil::Result<IGCLDeviceProperties, std::string> result{ GetDeviceProperties(device) };
		if (result.IsError())
		{
			LOG_ERROR_BREAK(::Intel::INTEL_LOGGER, "{}", result.ErrorValue());
			continue;
		}

		IGCLDeviceProperties device_properties{ result.ValidValue() };

		// Supports display and 3D
		// Flags checked are CTL_SUPPORTED_FUNCTIONS_FLAG_DISPLAY, CTL_SUPPORTED_FUNCTIONS_FLAG_3D
		// Other ignored flags : CTL_SUPPORTED_FUNCTIONS_FLAG_MEDIA
		const bool supports_rendering{ (device_properties.Properties.supported_subfunction_flags & ::CTL_SUPPORTED_FUNCTIONS_FLAG_DISPLAY) > 0 && 
			(device_properties.Properties.supported_subfunction_flags & ::CTL_SUPPORTED_FUNCTIONS_FLAG_3D) > 0 };
		LOG_INFO(::Intel::INTEL_LOGGER, "Found device LUID = ({}, {}), supports rendering = {}, driver version = {}", device_properties.WindowsLUID.LowPart, device_properties.WindowsLUID.HighPart, supports_rendering, device_properties.Properties.driver_version);
		LOG_INFO(::Intel::INTEL_LOGGER, "\t Name = {}", device_properties.Properties.name);
	}
}

void Intel::OnUnload() noexcept
{
	LOG_INFO(::Intel::INTEL_LOGGER, "OnUnload called. Unloading Intel plugin.");

	if (IGCLAPIHandle)
	{
		if (!DeinitializeIGCL(IGCLAPIHandle))
		{
			LOG_ERROR_BREAK(::Intel::INTEL_LOGGER, "Failed to deinitialize IGCL.");
			return;
		}
	}
}
