#include <service/ServiceRegistry.h>

using namespace Earendil::Service;

std::unique_ptr<ServiceRegistry> ServiceRegistry::Instance{ nullptr };
std::once_flag ServiceRegistry::InstanceCreatedFlag{};

ServiceRegistry& ServiceRegistry::GetInstance()
{
	// Thread safe
	std::call_once(InstanceCreatedFlag, []() {
		ASSERT_EQUAL(Instance, nullptr);

		// First access, create the unique ServiceRegistry singleton instance.
		Instance = std::make_unique<ServiceRegistry>();
		LOG_INFO(SERVICE_LOGGER, "Creating ServiceRegistry singleton.");
	});

	return *Instance;
}

void ServiceRegistry::Shutdown()
{
	if (!Instance)
	{
		return;
	}

	for (auto& [service_name, service_data] : Instance->Services)
	{
		if (service_data->GetImplementationsCount() > 0)
		{
			LOG_ERROR_BREAK(ServiceRegistry::SERVICE_LOGGER, "Service {} still has implementations registered.", service_name);
		}
	}

	Instance->Services.clear();
}

