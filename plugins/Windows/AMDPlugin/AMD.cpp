#include "AMD.h"

#include <common/GeneratedPlatformDefines.h> // EARENDIL_PLATFORM_WINDOWS
#include <common/Asserts.h> // ASSERT_EQUAL, ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_INFO, LOG_ERROR_BREAK, LOG_WARN


#if !defined(EARENDIL_PLATFORM_WINDOWS)
#error "AMD AGS is only compatible with Windows platforms. This plugin shouldn't be compiled on a non Windows platform."
#endif

EARENDIL_PLUGIN_IMPLEMENTATION(AMD)

void AMD::OnLoad() noexcept
{
	ASSERT_EQUAL(AGSContext, nullptr);

	// agsInitialize must be called before any other AGS function
	// agsInitialize must be called before ID3D12Device creation
	// agsInitialize can fail if no AMD GPU is present in the system or if no driver is installed
	// agsInitialize can fail if AMD driver version is pre 12.20

	// This will be filled by the call to agsInitialize
	::AGSGPUInfo gpu_info{};
	// The second parameter is a pointer to a const AGSConfiguration. It allows to override default memory allocation functions, instead of malloc and free.
	::AGSReturnCode status{ ::agsInitialize(AGS_CURRENT_VERSION, nullptr, &AGSContext, /* out */ &gpu_info)};
	if (status == ::AGS_NO_AMD_DRIVER_INSTALLED)
	{
		LOG_INFO(::AMD::AMD_LOGGER, "No AMD GPU or driver found. AMD plugin won't register any feature.");
		return;
	}
	else if (status == ::AGS_LEGACY_DRIVER)
	{
		LOG_WARN(::AMD::AMD_LOGGER, "No compatible AMD GPU driver found, please update the driver. AMD plugin won't register any feature.");
		return;
	}
	else if (status != ::AGS_SUCCESS)
	{
		LOG_ERROR_BREAK(::AMD::AMD_LOGGER, "agsInitialize failed with error code : {}.", static_cast<int>(status));
		return;
	}
	else
	{
		ASSERT_N_EQUAL(AGSContext, nullptr);
		LOG_INFO(::AMD::AMD_LOGGER, "AMD AGS initialization succeeded. AMD driver version : {}, Radeon Software version : {}, Number of AMD GPUs in system : {}.", gpu_info.driverVersion, gpu_info.radeonSoftwareVersion, gpu_info.numDevices);
	}

	LOG_INFO(::AMD::AMD_LOGGER, "AMD AGS library version : {} (compiled against : {}).", agsGetVersionNumber(), AGS_CURRENT_VERSION);
	LOG_INFO(::AMD::AMD_LOGGER, "AMD driver version : {}.", gpu_info.driverVersion);
	LOG_INFO(::AMD::AMD_LOGGER, "AMD radeon software version : {}.", gpu_info.radeonSoftwareVersion);
	for (int i{ 0 }; i < gpu_info.numDevices; ++i)
	{
		ASSERT_N_EQUAL(gpu_info.devices, nullptr);
		LOG_INFO(::AMD::AMD_LOGGER, "AMD device {} : {}", i, gpu_info.devices[i].adapterString);
	}
	
}

void AMD::OnUnload() noexcept
{
	if (AGSContext)
	{
		if (::AGSReturnCode status{ ::agsDeInitialize(AGSContext) }; status != ::AGS_SUCCESS)
		{
			LOG_ERROR_BREAK(::AMD::AMD_LOGGER, "agsDeInitialize failed with error code : {}.", static_cast<int>(status));
			return;
		}
	}
}
