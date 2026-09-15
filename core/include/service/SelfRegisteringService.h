#pragma once

#ifndef EARENDIL_CORE_SERVICE_SELF_REGISTERING_SERVICE_H
#define EARENDIL_CORE_SERVICE_SELF_REGISTERING_SERVICE_H

#include <service/Service.h> // ServiceInterface
#include <service/ServiceRegistry.h> // ServiceRegistry

namespace Earendil::Service
{
	/**
	 * @brief This is a utility base class for handling automatic registering and unregistering of a service implementation.
	 * This ties the calls to RegisterImplementation and UnregisterImplementation to the actual lifetime of the instance, RAII-style.
	 * It uses the CRTP :
	 * 
	 * class MyServiceImplementation : public SelfRegisteringService<MyService>
	 * 
	 * This is commonly used in plugins. It is recommended to create the instance in OnLoad and to destroy in in OnUnload to support hot reload in the future.
	 * 
	 * @tparam T The service interface.
	 */
	template<ServiceInterface T>
	class SelfRegisteringService : public T
	{
	protected:
		SelfRegisteringService();
		virtual ~SelfRegisteringService();
	};

	template<ServiceInterface T>
	inline SelfRegisteringService<T>::SelfRegisteringService()
	{
		ServiceRegistry::GetInstance().RegisterImplementation<T>(this);
	}

	template<ServiceInterface T>
	inline SelfRegisteringService<T>::~SelfRegisteringService()
	{
		// At this point, "this" is in a weird state, the outer derived object has executed its destructor, we have to be careful with how data is accessed
		ServiceRegistry::GetInstance().UnregisterImplementation<T>(this);
	}
}

#endif // EARENDIL_CORE_SERVICE_SELF_REGISTERING_SERVICE_H