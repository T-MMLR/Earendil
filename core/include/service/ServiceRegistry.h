#pragma once

#ifndef EARENDIL_CORE_SERVICE_SERVICE_MANAGER_H
#define EARENDIL_CORE_SERVICE_SERVICE_MANAGER_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <service/Service.h> // Service

#include <memory> // std::unique_ptr, std::shared_ptr
#include <unordered_map> // std::unordered_map
#include <string> // std::string
#include <type_traits> // std::is_base_of_v
#include <any> // std::any
#include <functional> // std::function

namespace Earendil::Service
{
	// TODO : rename to service registry
	class ServiceRegistry final
	{
		// Allows GetInstance to use std::make_unique to create a ServiceRegistry instance, although ServiceRegistry's default constructor is private
		// Another option would be to create a std::unique_ptr<ServiceRegistry>(new ServiceRegistry()) directly within GetInstance, as we can access the private constructor
		friend std::unique_ptr<ServiceRegistry> std::make_unique<ServiceRegistry>();

	public:
		[[nodiscard]] EARENDIL_API static ServiceRegistry& GetInstance();

		// TODO : make a parameterless version, that directly uses make_shared to create the service
		template<typename ImplInterface>
		void RegisterService(std::shared_ptr<Service<ImplInterface>> ServiceInstance)
		{
			if (ServiceInstance)
			{
				const std::string_view serviceName = Service<ImplInterface>::GetServiceUniqueName();
				// TODO : check if already present
				Services[serviceName] = ServiceInstance;
			}
			// TODO : log error
		}

		template<typename ImplInterface>
		bool UnregisterService()
		{
			const std::string_view serviceName = Service<ImplInterface>::GetServiceUniqueName();
			return Services.erase(serviceName) != 0;
		}

		template<typename ImplInterface>
		std::shared_ptr<Service<ImplInterface>> GetService() const
		{
			const std::string_view serviceName = Service<ImplInterface>::GetServiceUniqueName();
			auto it = Services.find(serviceName);
			if (it != Services.end())
			{
				return std::static_pointer_cast<Service<ImplInterface>>(it->second);
			}
			else
			{
				return nullptr;
			}
		}

		template<typename ImplInterface>
		bool ForEachImplementation(std::function<void(ImplInterface*)> UnaryFunc)
		{
			// TODO : if ImplInterface not found, return false
			const std::string_view serviceName = Service<ImplInterface>::GetServiceUniqueName();
			auto it = Services.find(serviceName);
			if (it != Services.end())
			{
				std::shared_ptr<Service<ImplInterface>> Service = std::static_pointer_cast<Service<ImplInterface>>>(it->second);
				for (ImplInterface *Impl : Service->Implementations)
				{
					UnaryFunc(Impl);
				}

				return true;
			}
			else
			{
				return false;
			}

		}

	private:
		ServiceRegistry() = default;

	private:
		static inline std::unique_ptr<ServiceRegistry> Instance{ nullptr };

		std::unordered_map<std::string_view, std::shared_ptr<IService>> Services;
	};

}

#endif // EARENDIL_CORE_SERVICE_SERVICE_MANAGER_H