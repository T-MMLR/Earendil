#include <graphics/IDisplayManagementService.h>

#include <graphics/IGraphicsOutputDevice.h> // IGraphicsOutputDevice

using namespace Earendil::Graphics;

bool IDisplayManagementService::IsContextCompatible(ContextCompatibilityType Context) const
{
    // On laptops, the main display is owned by the iGPU, except for more recent gaming laptops with a MUX switch, if it is configured to use the dGPU directly.
    // IDXGIAdapter::EnumOutputs can access all displays, but NVAPI can only enumerate and controls displays owned by the NVidia dGPU.
    if (Context.OutputDevice && !IDisplayManagementService::CanAccessMonitor(*Context.OutputDevice))
    {
        return false;
    }
    return IsContextCompatible_Internal(Context);
}

bool IDisplayManagementService::CanAccessMonitor(const IGraphicsOutputDevice& Monitor) const
{
    if (!Monitor.IsCurrentlyActive())
    {
        return false;
    }
    return CanAccessMonitor(Monitor.GetConnectedMonitorHandle());
}
