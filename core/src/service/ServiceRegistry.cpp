#include <service/ServiceRegistry.h>

using namespace Earendil::Service;

std::unique_ptr<ServiceRegistry> ServiceRegistry::Instance{ nullptr };

ServiceRegistry& ServiceRegistry::GetInstance()
{
	// TODO : make thread safe
	if (Instance)
	{
		return *Instance;
	}
	else
	{
		// First access, create the unique ServiceRegistry singleton instance.
		Instance = std::make_unique<ServiceRegistry>();
		LOG_INFO(SERVICE_LOGGER, "Creating ServiceRegistry singleton.");
		return *Instance;
	}
}

