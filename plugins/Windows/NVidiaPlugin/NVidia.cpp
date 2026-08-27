#include "NVidia.h"

#include <common/GeneratedPlatformDefines.h> // EARENDIL_PLATFORM_WINDOWS
#include <common/Asserts.h> // ASSERT_EQUAL, ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_INFO, LOG_ERROR

#include "NVidiaDisplayManagementService.h" // NVidiaDisplayManagementService
#include "NVAPIUtils.h" // IsRunningOnNonMUXLaptop

#include <nvapi.h> // NvAPI_Initialize, NvAPI_Unload, NvAPI_Status, NvAPI_GetErrorMessage, NvAPI_GetInterfaceVersionStringEx, NvAPI_Event_RegisterCallback

#if !defined(EARENDIL_PLATFORM_WINDOWS)
	#error "NVAPI is only compatible with Windows platforms. This plugin shouldn't be compiled on a non Windows platform."
#endif

// NVAPI docs : https://docs.nvidia.com/nvapi/documentation.html

// NVAPI is statically linked against the plugin.
// Calling NvAPI_Initialize() must be called (before any other NVAPI function), which will load the nvapi.dll at runtime provided by the driver.

EARENDIL_PLUGIN_IMPLEMENTATION(NVidia)

// __cdecl is not portable, but as this plugin is only meant for Windows, this is okay
static void __cdecl HandleOutputModeChange(NV_DISPLAY_OUTPUT_MODE_CHANGE_EVENT_DATA* Data, void* Params)
{
	ASSERT_N_EQUAL(Data, nullptr);
	ASSERT_N_EQUAL(Params, nullptr);

	LOG_INFO(::NVidia::NVIDIA_LOGGER, "Output mode change event : display ID {}, mode {}.", Data->displayId, Data->outputMode);

	NVidia* plugin{ static_cast<NVidia*>(Params) };
	std::shared_ptr<Earendil::Graphics::NVidiaDisplayManagementService> service{ plugin->GetDisplayManagementService() };
	if (!service)
	{
		return;
	}
}

static void __cdecl HandleColorimetryChange(NV_DISPLAY_COLORIMETRY_CHANGE_EVENT_DATA *Data, void *Params)
{
	ASSERT_N_EQUAL(Data, nullptr);
	ASSERT_N_EQUAL(Params, nullptr);

	LOG_INFO(::NVidia::NVIDIA_LOGGER, "Colorimetry mode change event : display ID {}.", Data->displayId);

	NVidia* plugin{ static_cast<NVidia*>(Params) };
	std::shared_ptr<Earendil::Graphics::NVidiaDisplayManagementService> service{ plugin->GetDisplayManagementService() };
	if (!service)
	{
		return;
	}
}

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

	// Output display mode change callback
	::NV_EVENT_REGISTER_CALLBACK nvapi_callback_output_mode{};
	nvapi_callback_output_mode.nvCallBackFunc.nvDisplayOutputModeChangeEventCallback = &HandleOutputModeChange;
	nvapi_callback_output_mode.callbackParam = this;
	nvapi_callback_output_mode.eventId = NV_EVENT_TYPE_DISPLAY_OUTPUT_MODE_CHANGE;
	nvapi_callback_output_mode.version = NV_EVENT_REGISTER_CALLBACK_VERSION;
	if (const ::NvAPI_Status callback_status{ ::NvAPI_Event_RegisterCallback(&nvapi_callback_output_mode, &EventOutputModeChangeHandle) }; callback_status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = NvAPI_GetErrorMessage(callback_status, error_message);
		LOG_ERROR(::NVidia::NVIDIA_LOGGER, "Failed to register NVAPI event 'Output mode change' callback. NvAPI_Event_RegisterCallback error : '{}'.", error_message);
	}

	// Colorimetry change callback
	::NV_EVENT_REGISTER_CALLBACK nvapi_callback_colorimetry{};
	nvapi_callback_colorimetry.nvCallBackFunc.nvDisplayColorimetryChangeEventCallback = &HandleColorimetryChange;
	nvapi_callback_colorimetry.callbackParam = this;
	nvapi_callback_colorimetry.eventId = NV_EVENT_TYPE_DISPLAY_COLORIMETRY_CHANGE;
	nvapi_callback_colorimetry.version = NV_EVENT_REGISTER_CALLBACK_VERSION;
	if (const ::NvAPI_Status callback_status{ ::NvAPI_Event_RegisterCallback(&nvapi_callback_colorimetry, &EventOutputModeChangeHandle) }; callback_status != ::NvAPI_Status::NVAPI_OK)
	{
		::NvAPI_ShortString error_message{};
		std::ignore = NvAPI_GetErrorMessage(callback_status, error_message);
		LOG_ERROR(::NVidia::NVIDIA_LOGGER, "Failed to register NVAPI event 'Colorimetry change' callback. NvAPI_Event_RegisterCallback error : '{}'.", error_message);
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

	if (EventOutputModeChangeHandle)
	{
		if (const ::NvAPI_Status unregister_status{ ::NvAPI_Event_UnregisterCallback(EventOutputModeChangeHandle) }; unregister_status != ::NvAPI_Status::NVAPI_OK)
		{
			::NvAPI_ShortString error_message{};
			std::ignore = NvAPI_GetErrorMessage(unregister_status, error_message);
			LOG_ERROR(::NVidia::NVIDIA_LOGGER, "Failed to unregister NVAPI event 'Output mode change' callback. NvAPI_Event_UnregisterCallback error : '{}'.", error_message);
		}
		EventOutputModeChangeHandle = NVAPI_DEFAULT_HANDLE;
	}

	if (EventColorimetryChangeHandle)
	{
		if (const ::NvAPI_Status unregister_status{ ::NvAPI_Event_UnregisterCallback(EventColorimetryChangeHandle) }; unregister_status != ::NvAPI_Status::NVAPI_OK)
		{
			::NvAPI_ShortString error_message{};
			std::ignore = NvAPI_GetErrorMessage(unregister_status, error_message);
			LOG_ERROR(::NVidia::NVIDIA_LOGGER, "Failed to unregister NVAPI event 'Colorimetry change' callback. NvAPI_Event_UnregisterCallback error : '{}'.", error_message);
		}
		EventColorimetryChangeHandle = NVAPI_DEFAULT_HANDLE;
	}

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

std::shared_ptr<Earendil::Graphics::NVidiaDisplayManagementService> NVidia::GetDisplayManagementService()
{
	return ServiceInstance;
}
