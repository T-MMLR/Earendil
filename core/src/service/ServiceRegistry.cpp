#include <service/ServiceRegistry.h>

namespace Earendil
{
	Service::ServiceRegistry& Service::ServiceRegistry::GetInstance()
	{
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
}
