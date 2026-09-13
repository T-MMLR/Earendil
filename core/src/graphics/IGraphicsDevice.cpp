#include <graphics/IGraphicsDevice.h>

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