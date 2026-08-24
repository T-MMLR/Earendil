#pragma once

#ifndef EARENDIL_PLUGINS_INTEL_IGCL_UTILS_H
#define EARENDIL_PLUGINS_INTEL_IGCL_UTILS_H

#include <common/Result.h> // Result

#include <vector> // std::vector
#include <optional> // std::optional
#include <string> // std::string

#include <igcl_api.h> // igcl_api_handle_t, ctl_device_adapter_handle_t, ctl_device_adapter_properties_t, ctl_display_output_handle_t, ctl_display_properties_t

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif // NOMINMAX

#include <windows.h> // LUID

namespace Earendil::Intel
{
	/**
	 * @brief Because of how ctl_device_adapter_properties_t works, it can store a platform-specific device ID.
	 * On Windows, this would be a LUID. On another platform, that type might have a different size.
	 * That's why it isn't embedded in ctl_device_adapter_properties_t but rather stored as a pointer.
	 * 
	 * When looking at IGCL initialization pseudo-code (https://intel.github.io/drivers.gpu.control-library/Control/PROG_init.html) or the Samples provided :
	 * - They either malloc the LUID in the heap, or store an equally-size vector of LUIDs
	 * 
	 * These two approaches don't fit my usage. It want to avoid malloc (or new) as it can lead to more complex
	 * and error-prone memory management.
	 * 
	 * This wrapper class encapsulates both ctl_device_adapter_properties_t and the LUID.
	 * It uses RAII-style to safely handle the fact that the pointer ctl_device_adapter_properties_t::pDeviceID points to local member variable WindowsLUID.
	 * 
	 * See how it is handled by calling IGCLDeviceProperties::Update in the constructors and assignment operators.
	 * It support copy and move. No extra memory is allocated, no hidden new/malloc.
	 * 
	 * See : https://intel.github.io/drivers.gpu.control-library/Control/api.html#_CPPv431ctl_device_adapter_properties_t
	 */
	struct IGCLDeviceProperties final
	{
	
	public:
		// Default constructor
		IGCLDeviceProperties(::ctl_device_adapter_handle_t Handle) noexcept;
		// Copy constructor
		IGCLDeviceProperties(const IGCLDeviceProperties& Other) noexcept;
		// Move constructor
		IGCLDeviceProperties(IGCLDeviceProperties&& Other) noexcept;

		// Copy assignment operator
		IGCLDeviceProperties& operator=(const IGCLDeviceProperties& Other) noexcept;
		// Move assignment operator
		IGCLDeviceProperties& operator=(IGCLDeviceProperties&& Other) noexcept;

	private:
		void Update(bool GetProperties);

	public:
		::ctl_device_adapter_properties_t Properties{};
		::LUID WindowsLUID{};
		::ctl_device_adapter_handle_t DeviceHandle{};

		// Parsed device properties from Properties
		std::optional<std::string> DeviceName;
	};


	/**
	 * @brief Initializes IGCL API. Don't forget to keep the returned API handle to later call DeinitializeIGCL.
	 * 
	 * IGCL is available on all intel CPUs starting with Alder Lake (12th generation, with P-cores) and newer.
	 * It is a library provided by the Intel graphics driver, not to be included with the application.
	 * 
	 * @return The API handle (not nullptr) or an error message on failure.
	 */
	[[nodiscard]] Earendil::Result<::ctl_api_handle_t, std::string> InitializeIGCL();

	/**
	 * @brief Deinitializes IGCL API. Call with a valid API handle obtained from InitializeIGCL.
	 * @param Handle The API handle to close.
	 * @return true on success, false otherwise.
	 */
	[[nodiscard]] bool DeinitializeIGCL(::ctl_api_handle_t Handle);


	// ---------------------------- GRAPHICS DEVICE ----------------------------

	/**
	 * @brief Returns a vector of all device/adapter handles available to IGCL.
	 * @param Handle A valid IGCL API handle, obtained from InitializeIGCL.
	 * @return A vector of device/adapter handles or an empty vector if failed.
	 */
	[[nodiscard]] std::vector<::ctl_device_adapter_handle_t> GetAllDevices(::ctl_api_handle_t Handle);

	[[nodiscard]] Earendil::Result<IGCLDeviceProperties, std::string> GetDeviceProperties(::ctl_device_adapter_handle_t DeviceHandle);
	[[nodiscard]] Earendil::Result<::ctl_device_adapter_handle_t, std::string> GetDeviceHandleFromLUID(::ctl_api_handle_t Handle, ::LUID WindowsLUID);
	[[nodiscard]] Earendil::Result<IGCLDeviceProperties, std::string> GetDevicePropertiesFromLUID(::ctl_api_handle_t Handle, ::LUID WindowsLUID);
	
	// ---------------------------- GRAPHICS DISPLAY ----------------------------

	/**
	 * @brief Returns a vector of all displays connected to the device.
	 * @param Handle A valid IGCL device, obtained from GetAllDevices.
	 * @return A vector of display handles or an empty vector if failed.
	 */
	[[nodiscard]] std::vector<::ctl_display_output_handle_t> GetAllDisplays(::ctl_device_adapter_handle_t DeviceHandle);

	[[nodiscard]] Earendil::Result<::ctl_display_properties_t, std::string> GetDisplayProperties(::ctl_display_output_handle_t DisplayHandle);
	// TODO : expose ctlGetDisplayProperties
	// TODO : expose ctlGetFirmwareProperties
}

#endif // EARENDIL_PLUGINS_INTEL_IGCL_UTILS_H