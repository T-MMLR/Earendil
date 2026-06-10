#include "NVidia.h"

#include <common/GeneratedPlatformDefines.h> // EARENDIL_PLATFORM_WINDOWS
#include <common/Asserts.h> // ASSERT_EQUAL, ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_INFO, LOG_ERROR

#include "NVidiaDisplayManagementService.h" // NVidiaDisplayManagementService
#include "NVAPIUtils.h" // IsRunningOnNonMUXLaptop

#include <nvapi.h> // NvAPI_Initialize, NvAPI_Unload, NvAPI_Status, NvAPI_GetErrorMessage, NvAPI_GetInterfaceVersionStringEx

#if !defined(EARENDIL_PLATFORM_WINDOWS)
	#error "NVAPI is only compatible with Windows platforms. This plugin shouldn't be compiled on a non Windows platform."
#endif

// NVAPI docs : https://docs.nvidia.com/nvapi/documentation.html

// NVAPI is statically linked against the plugin.
// Calling NvAPI_Initialize() must be called (before any other NVAPI function), which will load the nvapi.dll at runtime provided by the driver.

EARENDIL_PLUGIN(NVidia)

void NVidia::OnLoad() noexcept
{
	LOG_INFO(::NVidia::NVIDIA_LOGGER, "OnLoad called. Registering NVidia display management service.");

	const ::NvAPI_Status initialize_status{ ::NvAPI_Initialize() };
	if (initialize_status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = NvAPI_GetErrorMessage(initialize_status, error_message);
		LOG_ERROR(::NVidia::NVIDIA_LOGGER, "Failed to initialize NVAPI. NvAPI_Initialize error : '{}'.", error_message);
	}
	else
	{
		LOG_INFO(::NVidia::NVIDIA_LOGGER, "Successfully initialized NVAPI.");
	}

	// Display NVAPI version
	::NvAPI_ShortString version_string{};
	if (::NvAPI_GetInterfaceVersionStringEx(version_string) == ::NvAPI_Status::NVAPI_OK)
	{
		LOG_INFO(::NVidia::NVIDIA_LOGGER, "NVAPI version : {}.", version_string);
	}
	else
	{
		LOG_ERROR(::NVidia::NVIDIA_LOGGER, "Failed to get NVAPI version string using NvAPI_GetInterfaceVersionStringEx.");
	}

	ASSERT_EQUAL(ServiceInstance, nullptr);
	ServiceInstance = std::make_shared<Earendil::Graphics::NVidiaDisplayManagementService>();

	LOG_INFO(::NVidia::NVIDIA_LOGGER, "Is primary display monitor available to NVIDIA GPU : {} (false = laptop with no MUX switch, Optimus mode).", Earendil::NVidia::IsRunningOnNonMUXLaptop());
}

void NVidia::OnUnload() noexcept
{
	LOG_INFO(::NVidia::NVIDIA_LOGGER, "OnUnload called. Unregistering NVidia display management service.");

	ASSERT_N_EQUAL(ServiceInstance, nullptr);
	ServiceInstance = nullptr;

	const ::NvAPI_Status unload_status{ ::NvAPI_Unload() };
	if (unload_status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = NvAPI_GetErrorMessage(unload_status, error_message);
		LOG_ERROR(::NVidia::NVIDIA_LOGGER, "Failed to unload NVAPI. NvAPI_Unload error : '{}'.", error_message);
	}
	else
	{
		LOG_INFO(::NVidia::NVIDIA_LOGGER, "Successfully unloaded NVAPI.");
	}
}
