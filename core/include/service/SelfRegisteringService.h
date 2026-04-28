#pragma once

#ifndef EARENDIL_CORE_SERVICE_SELF_REGISTERING_SERVICE_H
#define EARENDIL_CORE_SERVICE_SELF_REGISTERING_SERVICE_H

#include <service/Service.h> // ServiceInterface
#include <service/ServiceRegistry.h> // ServiceRegistry

namespace Earendil::Service
{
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
		ServiceRegistry::GetInstance().UnregisterImplementation<T>(this);
	}
}

#endif // EARENDIL_CORE_SERVICE_SELF_REGISTERING_SERVICE_H