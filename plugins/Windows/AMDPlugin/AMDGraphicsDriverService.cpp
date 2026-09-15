#include "AMDGraphicsDriverService.h"

#include <graphics/IGraphicsDevice.h> // IGraphicsDevice

#include "AMDUtils.h" // AGSToGraphicsDriverCompatibility

#include <common/Asserts.h> // ASSERT_N_EQUAL

using namespace Earendil::Graphics;

AMDGraphicsDriverService::AMDGraphicsDriverService(::AGSGPUInfo *Info) : GPUInfo{ Info }
{
    ASSERT_N_EQUAL(Info, nullptr);
}

Earendil::Result<GraphicsDriverVersion, std::string> AMDGraphicsDriverService::GetDriverVersion() const
{
    ASSERT_N_EQUAL(GPUInfo, nullptr);
    // In the future parse GPUInfo->radeonSoftwareVersion
    return Earendil::Valid<GraphicsDriverVersion>(GraphicsDriverVersion{0, 0, 0, 0});
}

Earendil::Result<GraphicsDriverCompatibility, std::string> AMDGraphicsDriverService::GetCurrentDriverVersionCompatibility() const
{
    ASSERT_N_EQUAL(GPUInfo, nullptr);
    const ::AGSDriverVersionResult result{ agsCheckDriverVersion(GPUInfo->radeonSoftwareVersion, AGS_CURRENT_VERSION) };
    return Earendil::Valid<GraphicsDriverCompatibility>(Earendil::AMD::AGSToGraphicsDriverCompatibility(result));
}

std::string AMDGraphicsDriverService::GetDriverVersionDescription() const
{
    return std::string(GPUInfo->radeonSoftwareVersion);
}

void AMDGraphicsDriverService::ClearShaderCache() const
{
    // Maybe use : agsDriverExtensionsDX11_SetDiskShaderCacheEnabled
}

bool AMDGraphicsDriverService::IsContextCompatible_Internal(const ContextCompatibilityType& Context) const
{
    return Context.GraphicsDevice.GetKnownVendor() == GraphicsDeviceVendor::AMD;
}
