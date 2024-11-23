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
			Instance = std::make_unique<ServiceRegistry>();
			return *Instance;
		}
	}
}
