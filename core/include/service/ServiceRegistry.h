#pragma once

#ifndef EARENDIL_CORE_SERVICE_SERVICE_MANAGER_H
#define EARENDIL_CORE_SERVICE_SERVICE_MANAGER_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <service/Service.h> // IServiceData, ServiceData, ServiceInterface, ServiceInterfaceParameterlessCompatibility, ServiceInterfaceContextCompatibility
#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_INFO, LOG_ERROR_BREAK
#include <plugin/CommonPlugin.h> // IPlugin

#include <memory> // std::unique_ptr, std::shared_ptr
#include <unordered_map> // std::unordered_map
#include <vector> // std::vector
#include <string> // std::string
#include <concepts> // std::derived_from, std::predicate
#include <any> // std::any
#include <functional> // std::function
#include <algorithm> // std::find
#include <optional> // std::optional, std::nullopt
#include <ranges> // std::ranges, std::views::empty, std::views::filter
#include <algorithm> // std::ranges::copy_if
#include <iterator> // std::back_inserter
#include <mutex> // std::once_flag, std::call_once
#include <type_traits> // std::invoke_result_t
#include <functional> // std::invoke
#include <utility> // std::forward


namespace Earendil::Service
{
	/**
	 * @brief This class is a singleton that holds all services types and their implementations, registered at runtime.
	 * Access the unique service registry singleton with ServiceRegistry::GetInstance (static method).
	 * 
	 * See : https://johnfarrier.com/the-service-locator-pattern-a-robust-c-implementation/
	 * -> IService is an abstract non-template class
	 * -> Has a getTypeIndex method, which returns a std::type_index
	 * -> Each service interface derives from IService and provides new pure abstract methods
	 * -> Service implementations derive from ServiceBase<T>, where T is the service interface
	 * -> Services are registered in a std::map<std::type_index, std::shared_ptr<IService>>
	 * -> Single service implementation for each service interface
	 * See : https://github.com/Seng3694/ServiceLocator
	 * -> Uses RTTI (typeid), even though it doens't use the polymorphic version, some compilers might not allow typeid(<static type>) if RTTI is disabled
	 * -> Lazy initialization of instances
	 */
	class ServiceRegistry final
	{
		// Allows GetInstance to use std::make_unique to create a ServiceRegistry instance, although ServiceRegistry's default constructor is private
		// Another option would be to create a std::unique_ptr<ServiceRegistry>(new ServiceRegistry()) directly within GetInstance, as we can access the private constructor
		friend constexpr std::unique_ptr<ServiceRegistry> std::make_unique<ServiceRegistry>();

	public:
		/**
		 * @brief Singleton getter. Thread safe access and creation.
		 * @return The singleton instance.
		 */
		[[nodiscard]] EARENDIL_API static ServiceRegistry& GetInstance();
		/**
		 * @brief Call this before the ServiceRegistry destructor gets called.
		 * During application exit for example.
		 * You can't rely of static variable destruction.
		 * 
		 * Clears all the services and their data, checking if there are any remaining implementations.
		 */
		[[nodiscard]] EARENDIL_API static void Shutdown();

		/**
		 * @return nullptr if the service is not found. 
		 */
		template<ServiceInterface T>
		[[nodiscard]] std::shared_ptr<ServiceData<T>> GetService() const;

		/**
		 * @brief This template function unregisters a specific service and all its associated implementations.
		 * Ideally, you want to use the service's interface class as the template type parameter "ServiceInterface".
		 * You could also pass in any derived implementation class.
		 * 
		 * @tparam ServiceInterface The service's interface class. It needs to define a static ServiceUniqueName variable.
		 * @return true if the service was correctly unregistered, false if it wasn't found.
		 */
		template<ServiceInterface T>
		[[nodiscard]] bool UnregisterService();

		template<ServiceInterface T, typename ServiceInterfaceImpl> requires std::derived_from<ServiceInterfaceImpl, T>
		void RegisterImplementation(ServiceInterfaceImpl *NewImplementation, Earendil::Plugin::IPlugin *Owner = nullptr);

		template<ServiceInterface T, typename ServiceInterfaceImpl> requires std::derived_from<ServiceInterfaceImpl, T>
		void UnregisterImplementation(ServiceInterfaceImpl *Implementation);

		template<ServiceInterface T>
		[[nodiscard]] T& GetImplementationByIndex(std::size_t Index) const;

		template<ServiceInterface T>
		[[nodiscard]] std::size_t GetImplementationsCount() const;

		template<ServiceInterface T>
		[[nodiscard]] T* GetPreferredImplementation() const;

		template<ServiceInterface T>
		[[nodiscard]] std::vector<T*> GetCompatibleImplementations(const T::ContextCompatibilityType& Context) const;
		template<ServiceInterface T>
		[[nodiscard]] std::vector<T*> GetCompatibleImplementations() const;
		// These variants return a non-owning view. Use the result immediately as it can get invalidated.
		template<ServiceInterface T> requires ServiceInterfaceParameterlessCompatibility<T>
		[[nodiscard]] auto GetCompatibleImplementationsView() const;
		template<ServiceInterface T> requires ServiceInterfaceContextCompatibility<T>
		[[nodiscard]] auto GetCompatibleImplementationsView(const T::ContextCompatibilityType& Context) const;

		// In C++26, use std::function_ref for self-documenting callable type
		template<ServiceInterface T, typename SelfT, typename Func> requires ServiceInterfaceParameterlessCompatibility<T>
		void ExecuteOnCompatibleImplementations(this SelfT&& Self, Func&& Callable);
		template<ServiceInterface T, typename SelfT, typename Func> requires ServiceInterfaceContextCompatibility<T>
		void ExecuteOnCompatibleImplementations(this SelfT&& Self, Func&& Callable, const T::ContextCompatibilityType& Context);

		template<ServiceInterface T, typename Func> requires ServiceInterfaceContextCompatibility<T> && std::predicate<Func, T*, const typename T::ContextCompatibilityType&>
		[[nodiscard]] T* GetFirstCompatibleImplementationWithPredicate(const T::ContextCompatibilityType& Context, Func&& Callable) const;

		template<ServiceInterface T, typename Func> requires ServiceInterfaceParameterlessCompatibility<T> && std::predicate<Func, T*>
		[[nodiscard]] T* GetFirstCompatibleImplementationWithPredicate(Func&& Callable) const;

		template<ServiceInterface T>
		[[nodiscard]] T* GetFirstCompatibleImplementation(const T::ContextCompatibilityType& Context) const;
		template<ServiceInterface T>
		[[nodiscard]] T* GetFirstCompatibleImplementation() const;

		template<typename SelfT, ServiceInterface T, typename Func> requires ServiceInterfaceParameterlessCompatibility<T>
		[[nodiscard]] auto ExecuteOnFirstCompatibleImplementation(this SelfT&& Self, Func&& Callable) -> std::optional<std::invoke_result_t<Func, T&>>;

		template<typename SelfT, ServiceInterface T, typename Func> requires ServiceInterfaceContextCompatibility<T>
		[[nodiscard]] auto ExecuteOnFirstCompatibleImplementation(this SelfT &&Self, const T::ContextCompatibilityType &Context, Func &&Callable) -> std::optional<std::invoke_result_t<Func, const typename T::ContextCompatibilityType &, T &>>;

		template<ServiceInterface T>
		bool ForEachImplementation(std::function<void(T*)> UnaryFunc);

	private:
		/**
		 * @brief The service registry's constructor is not available except to the class's internals.
		 * As ServiceRegistry is a singleton type, access the unique instance through ServiceRegistry::GetInstance.
		 */
		ServiceRegistry() = default;


		template<ServiceInterface T>
		[[nodiscard]] std::shared_ptr<ServiceData<T>> GetOrCreateServiceData();

	public:
		/**
		 * @brief The logger name of the service registry. By convention, all logger names start with the prefix "Log".
		 */
		static inline const char *const SERVICE_LOGGER{ "LogService" };

	private:
		/**
		 * @brief The unique singleton instance. Access (or create) it through ServiceRegistry::GetInstance.
		 */
		static std::unique_ptr<ServiceRegistry> Instance;

		static std::once_flag InstanceCreatedFlag;

		/**
		 * @brief This is the actual storage that associates :
		 * - A service unique ID (in the future, it would be a wrapper type instead of an std::string)
		 * - A list of implementations, all deriving from the same base interface for the same service ID, wrapped in a IService class instance
		 */
		std::unordered_map<std::string, std::shared_ptr<IServiceData>> Services;
	};

	template<ServiceInterface T>
	inline std::shared_ptr<ServiceData<T>> ServiceRegistry::GetService() const
	{
		const std::string service_name{ T::ServiceUniqueName };
		auto it{ Services.find(service_name) };
		if (it != Services.end())
		{
			return std::static_pointer_cast<ServiceData<T>>(it->second);
		}
		return nullptr;
	}

	/**
	* @brief This template function unregisters a specific service and all its associated implementations.
	* Ideally, you want to use the service's interface class as the template type parameter "ServiceInterface".
	* You could also pass in any implementation class.
	*
	* @tparam ServiceInterface The service's interface class. It needs to define a static GetServiceUniqueName method.
	* @return true if the service was correctly unregistered, false if it wasn't found.
	*/
	template<ServiceInterface T>
	inline bool ServiceRegistry::UnregisterService()
	{
		const std::string& service_name{ T::ServiceUniqueName };
		const bool unregistered{ Services.erase(service_name) != 0 };
		if (unregistered)
		{
			LOG_INFO(SERVICE_LOGGER, "Unregistered service '{}' and all its implementations.", service_name);
		}
		// Once the Service<T> instance will be destroyed the OnImplementationUnregistered callback
		// will be called in the destructor.
		return unregistered;
	}

	template<ServiceInterface T, typename ServiceInterfaceImpl> requires std::derived_from<ServiceInterfaceImpl, T>
	inline void ServiceRegistry::RegisterImplementation(ServiceInterfaceImpl *NewImplementation, Earendil::Plugin::IPlugin *Owner /* = nullptr */)
	{
		static_assert(std::derived_from<ServiceInterfaceImpl, T>, "The provided implementation type doesn't derive from the type of service interface.");
		ASSERT_N_EQUAL(NewImplementation, nullptr);
		// If the service data doesn't exist yet, it will be created
		const std::shared_ptr<ServiceData<T>>& service{ GetOrCreateServiceData<T>() };
		ASSERT_N_EQUAL(service, nullptr);
		Earendil::EmptyResult<std::string> res{ service->RegisterImplementation(NewImplementation, Owner) };
		if (res.IsError())
		{
			LOG_ERROR_BREAK(SERVICE_LOGGER, "Could not register implementation for service '{}' : '{}'.", T::ServiceUniqueName, res.ErrorValue());
		}
	}

	template<ServiceInterface T, typename ServiceInterfaceImpl> requires std::derived_from<ServiceInterfaceImpl, T>
	inline void ServiceRegistry::UnregisterImplementation(ServiceInterfaceImpl *Implementation)
	{
		static_assert(std::derived_from<ServiceInterfaceImpl, T>, "The provided implementation type doesn't derive from the type of service interface.");
		ASSERT_N_EQUAL(Implementation, nullptr);
		const std::shared_ptr<ServiceData<T>> service{ GetService<T>() };
		// GetService will not create a service if it doesn't exist. It will return nullptr.
		// In that case, the caller shouldn't have called UnregisterImplementation in the first place.
		ASSERT_N_EQUAL(service, nullptr);

		Earendil::EmptyResult<std::string> res{ service->UnregisterImplementation(Implementation) };
		if (res.IsError())
		{
			LOG_ERROR_BREAK(SERVICE_LOGGER, "Could not unregister implementation for service '{}' : '{}'.", T::ServiceUniqueName, res.ErrorValue());
		}
	}

	template<ServiceInterface T>
	inline T& ServiceRegistry::GetImplementationByIndex(std::size_t Index) const
	{
		const std::shared_ptr<ServiceData<T>> service{ GetService<T>() };
		// GetService will not create service data if it doesn't already exist.
		// You should first query if the service exists, and then access this method.
		ASSERT_N_EQUAL(service, nullptr);

		const std::size_t implementations_count{ GetImplementationsCount<T>() };
		if (Index >= implementations_count)
		{
			LOG_ERROR_BREAK(SERVICE_LOGGER, "Tried to access implementation at index {} for service '{}' (implementations count : {}).", Index, T::GetServiceUniqueName(), implementations_count);
		}

		T *const implementation{ service->Implementations[Index] };
		if (implementation)
		{
			return *implementation;
		}
		else
		{
			LOG_ERROR_BREAK(SERVICE_LOGGER, "Implementation at index {} for service '{}' wasn't valid (nullptr).", Index, T::GetServiceUniqueName());
			return *implementation;
		}
	}

	template<ServiceInterface T>
	inline std::size_t ServiceRegistry::GetImplementationsCount() const
	{
		const std::shared_ptr<ServiceData<T>> service{ GetService<T>() };
		ASSERT_N_EQUAL(service, nullptr);
		return service->Implementations.size();
	}

	template<ServiceInterface T>
	inline T *ServiceRegistry::GetPreferredImplementation() const
	{
		const std::shared_ptr<ServiceData<T>> service{ GetService<T>() };
		if (service)
		{
			return service->GetPreferredImplementation();
		}
		else
		{
			// If service doesn't exist
			return nullptr;
		}
	}

	template<ServiceInterface T>
	inline std::vector<T*> ServiceRegistry::GetCompatibleImplementations(const T::ContextCompatibilityType& Context) const
	{
		const std::shared_ptr<ServiceData<T>> service{ GetService<T>() };
		if (service && service->Implementations.size() > 0)
		{
			std::vector<T*> out;
			std::ranges::copy_if(service->Implementations, std::back_inserter(out), [&Context](T* impl) -> bool
				{
					if constexpr (requires{ typename T::ContextCompatibilityType;  })
					{
						return impl->IsContextCompatible(Context);
					}
					else
					{
						return impl->IsContextCompatible();
					}
				});
			return out;
		}
		else
		{
			// If service doesn't exist or there are no implementations available
			return {};
		}
	}

	template<ServiceInterface T>
	inline std::vector<T*> ServiceRegistry::GetCompatibleImplementations() const
	{
		const std::shared_ptr<ServiceData<T>> service{ GetService<T>() };
		if (service && !service->Implementations.empty())
		{
			std::vector<T*> out{};
			std::ranges::copy_if(service->Implementations, std::back_inserter(out), [](T* impl) -> bool
				{
					return impl->IsContextCompatible();
				});
			return out;
		}
		else
		{
			// If service doesn't exist or there are no implementations available
			return {};
		}
	}

	template<ServiceInterface T> requires ServiceInterfaceParameterlessCompatibility<T>
	inline auto ServiceRegistry::GetCompatibleImplementationsView() const
	{
		static decltype(ServiceData<T>::Implementations) EMPTY{};
		auto filter_compatible{
			[](T *impl) static -> bool {
				return impl->IsContextCompatible();
			}
		};
		const std::shared_ptr<ServiceData<T>> service{ GetService<T>() };
		if (service && !service->Implementations.empty())
		{
			return service->Implementations | std::views::filter(filter_compatible);
		}
		// Can't use std::views::empty<T*> as it is another type and won't work with return type deduction (auto)

		return EMPTY | std::views::filter(filter_compatible);
	}

	template<ServiceInterface T> requires ServiceInterfaceContextCompatibility<T>
	inline auto ServiceRegistry::GetCompatibleImplementationsView(const T::ContextCompatibilityType& Context) const
	{
		static decltype(ServiceData<T>::Implementations) EMPTY{};
		auto filter_compatible{
			[&Context](T *impl) -> bool {
				return impl->IsContextCompatible(Context);
			}
		};
		const std::shared_ptr<ServiceData<T>> service{ GetService<T>() };
		if (service && !service->Implementations.empty())
		{
			return service->Implementations | std::views::filter(filter_compatible);
		}
		// Can't use std::views::empty<T*> as it is another type and won't work with return type deduction (auto)

		return EMPTY | std::views::filter(filter_compatible);
	}

	template<ServiceInterface T, typename SelfT, typename Func> requires ServiceInterfaceParameterlessCompatibility<T>
	inline void ServiceRegistry::ExecuteOnCompatibleImplementations(this SelfT&& Self, Func&& Callable)
	{
		for (T *implementation : Self.GetCompatibleImplementationsView<T>())
		{
			ASSERT_N_EQUAL(implementation, nullptr);

			std::invoke(std::forward<Func>(Callable), *implementation);
		}
	}

	template<ServiceInterface T, typename SelfT, typename Func> requires ServiceInterfaceContextCompatibility<T>
	inline void ServiceRegistry::ExecuteOnCompatibleImplementations(this SelfT&& Self, Func&& Callable, const T::ContextCompatibilityType& Context)
	{
		for (T *implementation : Self.GetCompatibleImplementationsView<T>(Context))
		{
			ASSERT_N_EQUAL(implementation, nullptr);

			std::invoke(std::forward<Func>(Callable), Context, *implementation);
		}
	}

	template<ServiceInterface T, typename Func> requires ServiceInterfaceContextCompatibility<T>&& std::predicate<Func, T*, const typename T::ContextCompatibilityType&>
	inline T* ServiceRegistry::GetFirstCompatibleImplementationWithPredicate(const T::ContextCompatibilityType& Context, Func&& Callable) const
	{
		for (T* implementation : GetCompatibleImplementationsView<T>(Context))
		{
			ASSERT_N_EQUAL(implementation, nullptr);
			if (implementation->IsContextCompatible(Context) && Callable(implementation, Context))
			{
				return implementation;
			}
		}
		return nullptr;
	}

	template<ServiceInterface T, typename Func> requires ServiceInterfaceParameterlessCompatibility<T> && std::predicate<Func, T*>
	inline T* ServiceRegistry::GetFirstCompatibleImplementationWithPredicate(Func&& Callable) const
	{
		for (T* implementation : GetCompatibleImplementationsView<T>())
		{
			ASSERT_N_EQUAL(implementation, nullptr);
			if (implementation->IsContextCompatible() && Callable(implementation))
			{
				return implementation;
			}
		}
		return nullptr;
	}

	template<ServiceInterface T>
	inline T* ServiceRegistry::GetFirstCompatibleImplementation(const T::ContextCompatibilityType& Context) const
	{
		return GetFirstCompatibleImplementationWithPredicate<T>(Context, [](T*, const T::ContextCompatibilityType&) static -> bool {
			return true;
		});
		return nullptr;
	}

	template<ServiceInterface T>
	inline T* ServiceRegistry::GetFirstCompatibleImplementation() const
	{
		return GetFirstCompatibleImplementationWithPredicate<T>([](T*) static -> bool {
			return true;
		});
		return nullptr;
	}

	template<typename SelfT, ServiceInterface T, typename Func> requires ServiceInterfaceParameterlessCompatibility<T>
	inline auto ServiceRegistry::ExecuteOnFirstCompatibleImplementation(this SelfT&& Self, Func&& Callable) -> std::optional<std::invoke_result_t<Func, T&>>
	{
		T *const implementation{ Self.GetFirstCompatibleImplementation() };
		if (!implementation)
		{
			return std::nullopt;
		}
		return std::invoke(std::forward<Func>(Callable), *implementation);
	}

	template<typename SelfT, ServiceInterface T, typename Func> requires ServiceInterfaceContextCompatibility<T>
	inline auto ServiceRegistry::ExecuteOnFirstCompatibleImplementation(this SelfT&& Self, const T::ContextCompatibilityType& Context, Func&& Callable) -> std::optional<std::invoke_result_t<Func, const typename T::ContextCompatibilityType&, T&>>
	{
		T *const implementation{ Self.GetFirstCompatibleImplementation(Context) };
		if (!implementation)
		{
			return std::nullopt;
		}
		return std::invoke(std::forward<Func>(Callable), Context, *implementation);
	}

	template<ServiceInterface T>
	inline bool ServiceRegistry::ForEachImplementation(std::function<void(T*)> UnaryFunc)
	{
		std::shared_ptr<ServiceData<T>> service{ GetService<T>() };
		if (service)
		{
			for (T *Impl : service->Implementations)
			{
				std::invoke(UnaryFunc, Impl);
			}

			return true;
		}
		else
		{
			return false;
		}

	}

	template<ServiceInterface T>
	inline std::shared_ptr<ServiceData<T>> ServiceRegistry::GetOrCreateServiceData()
	{
		const std::string service_name{ T::ServiceUniqueName };

		std::shared_ptr<ServiceData<T>> found_service{ GetService<T>() };
		if (found_service)
		{
			return found_service;
		}

		// Create the service
		auto [service_it, emplaced] = Services.emplace(service_name, std::make_shared<ServiceData<T>>());
		ASSERT(emplaced);
		LOG_DEBUG(SERVICE_LOGGER, "Service of type '{}' has been created.", service_name);
		// service_it->second is a std::shared_ptr<IService>
		return std::static_pointer_cast<ServiceData<T>>(service_it->second);
	}

}

#endif // EARENDIL_CORE_SERVICE_SERVICE_MANAGER_H