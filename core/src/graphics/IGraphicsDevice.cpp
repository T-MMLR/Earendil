#include <graphics/IGraphicsDevice.h>

#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <graphics/driver/IGraphicsDriverService.h> // IGraphicsDriverService
#include <service/ServiceRegistry.h> // ServiceRegistry

using namespace Earendil::Graphics;
using namespace Earendil::Service;

IGraphicsDriverService* IGraphicsDevice::GetGraphicsDriverService() const
{
	IGraphicsDriverService::ContextCompatibilityType context
	{
		.GraphicsDevice = *this
	};
	return ServiceRegistry::GetInstance().GetFirstCompatibleImplementation<IGraphicsDriverService>(context);
}

std::vector<std::weak_ptr<IGraphicsOutputDevice>> IGraphicsDevice::GetGraphicsOutputDevicesConnectedToMonitor(Earendil::Graphics::MonitorHandle Monitor)
{
	ASSERT_N_EQUAL(Monitor, nullptr);

	std::vector<std::weak_ptr<IGraphicsOutputDevice>> result{};
	for (std::size_t index{ 0 }; index < GetGraphicsOutputDevicesCount(); ++index)
	{
		std::shared_ptr<IGraphicsOutputDevice> output{ GetGraphicsOutputDeviceByIndex(index) };
		ASSERT_N_EQUAL(output, nullptr);
		if (Monitor == output->GetConnectedMonitorHandle())
		{
			result.emplace_back(output);
		}
	}
	return result;
}