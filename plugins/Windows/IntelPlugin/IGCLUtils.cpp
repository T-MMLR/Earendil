#include "IGCLUtils.h"

#include <common/Asserts.h> // ASSERT_N_EQUAL

#include <cstddef> // std::uint32_t

#include <igcl_api.h> // ctl_init_args_t, ctl_api_handle_t, ctlInit, ctlClose, ctlEnumerateDevices, ctlGetDeviceProperties, ctlEnumerateDisplayOutputs, ctlGetDisplayProperties, CTL_MAKE_VERSION, CTL_IMPL_MAJOR_VERSION, CTL_IMPL_MINOR_VERSION, CTL_RESULT_SUCCESS

using namespace Earendil::Intel;

Earendil::Result<::ctl_api_handle_t, std::string> Earendil::Intel::InitializeIGCL()
{
	// See : https://intel.github.io/drivers.gpu.control-library/Control/api.html#ctl-init-args-t
	::ctl_init_args_t init_args{};
	init_args.Size = sizeof(init_args);
	init_args.Version = 0;
	init_args.AppVersion = CTL_MAKE_VERSION(CTL_IMPL_MAJOR_VERSION, CTL_IMPL_MINOR_VERSION);
	init_args.flags = 0;
	init_args.SupportedVersion = 0;
	init_args.ApplicationUID = {};

	::ctl_api_handle_t api_handle{ nullptr };

	// See : https://intel.github.io/drivers.gpu.control-library/Control/PROG_init.html
	// See : https://intel.github.io/drivers.gpu.control-library/Control/api.html#ctlinit

	const ::ctl_result_t result{ ctlInit(&init_args, &api_handle) };
	if (result == ::CTL_RESULT_SUCCESS)
	{
		ASSERT_N_EQUAL(api_handle, nullptr);
		return Earendil::Valid<::ctl_api_handle_t>(api_handle);
	}
	else if (result == ::CTL_RESULT_ERROR_LOAD)
	{
		return Earendil::Error<std::string>("Failed to load IGCL library. Make sure the Intel Graphics Driver is installed and up to date.");
	}

	return Earendil::Error<std::string>("Failed to initialize IGCL.");
}

bool Earendil::Intel::DeinitializeIGCL(::ctl_api_handle_t Handle)
{
	ASSERT_N_EQUAL(Handle, nullptr);

	// See : https://intel.github.io/drivers.gpu.control-library/Control/api.html#ctclose
	return ::ctlClose(Handle) == ::CTL_RESULT_SUCCESS;
}

std::vector<::ctl_device_adapter_handle_t> Earendil::Intel::GetAllDevices(::ctl_api_handle_t Handle)
{
	ASSERT_N_EQUAL(Handle, nullptr);

	std::uint32_t devices_count{ 0u };
	// See : https://intel.github.io/drivers.gpu.control-library/Control/api.html#ctlenumeratedevices
	if (::ctlEnumerateDevices(Handle, &devices_count, nullptr) != ::CTL_RESULT_SUCCESS)
	{
		return {};
	}
	std::vector<::ctl_device_adapter_handle_t> devices{};
	devices.resize(devices_count);
	if (::ctlEnumerateDevices(Handle, &devices_count, devices.data()) != ::CTL_RESULT_SUCCESS)
	{
		return {};
	}
	return devices;
}

Earendil::Result<IGCLDeviceProperties, std::string> Earendil::Intel::GetDeviceProperties(::ctl_device_adapter_handle_t DeviceHandle)
{
	ASSERT_N_EQUAL(DeviceHandle, nullptr);

	IGCLDeviceProperties DeviceProperties(DeviceHandle);

	return Earendil::Valid<IGCLDeviceProperties>(DeviceProperties);
}

Earendil::Result<::ctl_device_adapter_handle_t, std::string> Earendil::Intel::GetDeviceHandleFromLUID(::ctl_api_handle_t Handle, ::LUID WindowsLUID)
{
	ASSERT_N_EQUAL(Handle, nullptr);

	for (::ctl_device_adapter_handle_t device_handle : GetAllDevices(Handle))
	{
		Earendil::Result<IGCLDeviceProperties, std::string> result{ GetDeviceProperties(device_handle) };
		if (result.IsError())
		{
			return Earendil::Error<std::string>(result.ErrorValue());
		}
		else
		{
			const ::LUID device_luid{ result.ValidValue().WindowsLUID };
			if (device_luid.LowPart == WindowsLUID.LowPart && device_luid.HighPart == WindowsLUID.HighPart)
			{
				return Earendil::Valid<::ctl_device_adapter_handle_t>(device_handle);
			}
		}
	}

	return Earendil::Error<std::string>("No device handle found matching LUID.");
}

Earendil::Result<IGCLDeviceProperties, std::string> Earendil::Intel::GetDevicePropertiesFromLUID(::ctl_api_handle_t Handle, ::LUID WindowsLUID)
{
	ASSERT_N_EQUAL(Handle, nullptr);

	for (::ctl_device_adapter_handle_t device_handle : GetAllDevices(Handle))
	{
		Earendil::Result<IGCLDeviceProperties, std::string> result{ GetDeviceProperties(device_handle) };
		if (result.IsError())
		{
			return Earendil::Error<std::string>(result.ErrorValue());
		}
		else
		{
			IGCLDeviceProperties properties{ result.ValidValue() };
			const ::LUID device_luid{ properties.WindowsLUID };
			if (device_luid.LowPart == WindowsLUID.LowPart && device_luid.HighPart == WindowsLUID.HighPart)
			{
				return Earendil::Valid<IGCLDeviceProperties>(properties);
			}
		}
	}

	return Earendil::Error<std::string>("No device properties found matching LUID.");
}

std::vector<::ctl_display_output_handle_t> Earendil::Intel::GetAllDisplays(::ctl_device_adapter_handle_t DeviceHandle)
{
	ASSERT_N_EQUAL(DeviceHandle, nullptr);

	std::uint32_t displays_count{ 0u };
	// See : https://intel.github.io/drivers.gpu.control-library/Control/api.html#ctlenumeratedisplayoutputs
	if (::ctlEnumerateDisplayOutputs(DeviceHandle, &displays_count, nullptr) != ::CTL_RESULT_SUCCESS)
	{
		return {};
	}
	std::vector<::ctl_display_output_handle_t> displays{};
	displays.resize(displays_count);
	if (::ctlEnumerateDisplayOutputs(DeviceHandle, &displays_count, displays.data()) != ::CTL_RESULT_SUCCESS)
	{
		return {};
	}
	return displays;
}

Earendil::Result<::ctl_display_properties_t, std::string> Earendil::Intel::GetDisplayProperties(::ctl_display_output_handle_t DisplayHandle)
{
	ASSERT_N_EQUAL(DisplayHandle, nullptr);

	::ctl_display_properties_t display_properties{};
	display_properties.Size = sizeof(ctl_display_properties_t);

	if (::ctlGetDisplayProperties(DisplayHandle, &display_properties) == ::CTL_RESULT_SUCCESS)
	{
		return Earendil::Valid<::ctl_display_properties_t>(display_properties);
	}


	return Earendil::Error<std::string>("Failed to get display properties using ctlGetDisplayProperties.");
}



IGCLDeviceProperties::IGCLDeviceProperties(::ctl_device_adapter_handle_t Handle) noexcept : Properties{ 0 }, WindowsLUID{ 0 }, DeviceHandle{ Handle }
{
	Update(true);
}

IGCLDeviceProperties::IGCLDeviceProperties(const IGCLDeviceProperties& Other) noexcept : Properties{ Other.Properties }, WindowsLUID{ Other.WindowsLUID }, DeviceHandle{ Other.DeviceHandle }, DeviceName{ Other.DeviceName }
{
	Update(false);
}

IGCLDeviceProperties::IGCLDeviceProperties(IGCLDeviceProperties&& Other) noexcept : Properties{ Other.Properties }, WindowsLUID{ Other.WindowsLUID }, DeviceHandle{ Other.DeviceHandle }, DeviceName{ Other.DeviceName }
{
	Update(false);
}

IGCLDeviceProperties& IGCLDeviceProperties::operator=(const IGCLDeviceProperties& Other) noexcept
{
	if (this != &Other) {
		Properties = Other.Properties;
		WindowsLUID = Other.WindowsLUID;
		DeviceHandle = Other.DeviceHandle;
		DeviceName = Other.DeviceName;
		Update(false);
	}
	return *this;
}

IGCLDeviceProperties& IGCLDeviceProperties::operator=(IGCLDeviceProperties&& Other) noexcept
{
	if (this != &Other) {
		Properties = Other.Properties;
		WindowsLUID = Other.WindowsLUID;
		DeviceHandle = Other.DeviceHandle;
		DeviceName = Other.DeviceName;
		Update(false);
	}
	return *this;
}

void IGCLDeviceProperties::Update(bool GetProperties)
{
	Properties.Size = sizeof(ctl_device_adapter_properties_t);
	Properties.pDeviceID = &WindowsLUID;
	Properties.device_id_size = sizeof(::LUID);


	if (GetProperties)
	{
		// See : https://intel.github.io/drivers.gpu.control-library/Control/api.html#ctlgetdeviceproperties
		if (::ctlGetDeviceProperties(DeviceHandle, &Properties) == ::CTL_RESULT_SUCCESS)
		{
			DeviceName = Properties.name;
			return;
		}
		else
		{
			DeviceName = std::nullopt;
		}
	}
}
