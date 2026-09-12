#pragma once

#ifndef EARENDIL_CORE_SERVICE_SERVICE_H
#define EARENDIL_CORE_SERVICE_SERVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Result.h> // EmptyResult
#include <plugin/IPlugin.h> // IPlugin

#include <vector> // std::vector
#include <cstdint> // std::size_t
#include <string> // std::string
#include <algorithm> // std::find
#include <concepts> // std::same_as
#include <type_traits> // std::is_polymorphic_v, std::remove_cvref_t
#include <functional> // std::function

namespace Earendil::Service
{
	/**
	 * @brief The concept that every service base class must respect :
	 * - Being an abstract type
	 * - Having a static GetServiceUniqueName function (returning a const std::string&)
	 * 
	 * Inside the "requires" parameters, types are not looked up until une constraints are evaluated.
	 * 
	 * If T::ContextCompatibilityType doesn't exist, the requirement will fail but it won't be illegal to have a local parameter of that type.
	 * It is better than using std::declval.
	 */
	template<typename T>
	concept ServiceInterface = requires
	{
		// Static methods requirements : unique name static variable
		requires std::same_as<std::remove_cvref_t<decltype(T::ServiceUniqueName)>, const char*>;
		// Member methods requirements : compatibility check (0 or 1 context argument) member variable
		requires 
			// Case 1: has a ContextCompatibilityType type and a matching IsContextCompatible with that parameter type
			requires(T t, typename T::ContextCompatibilityType ctx) {
				typename T::ContextCompatibilityType;
				{ t.IsContextCompatible(ctx) } -> std::same_as<bool>;
			}
		||
			// Case 2: parameterless IsContextCompatible
			requires(T t) {
				{ t.IsContextCompatible() } -> std::same_as<bool>;
			};

		// OLD : takes a single parameter but not zero
		// { t.IsContextCompatible(c) } -> std::same_as<bool>;
		// typename T::ContextCompatibilityType;
		std::is_abstract_v<T>;
	};

	template<ServiceInterface T>
	using GetPreferredImplementationCallback = std::function<T*(const std::vector<T*>&)>;
	template<ServiceInterface T>
	using ImplementationRegistryOperationCallback = std::function<void(T&)>;

	/**
	 * @brief Non-template base class for a service's data.
	 * This type will be used for storing instances of different template types in a container.
	 */
	class IServiceData
	{
	public:
		virtual ~IServiceData() = default;
		virtual std::size_t GetImplementationsCount() const = 0;
	};


	/**
	 * @brief Templated base class for storing a service (type T)'s data and implementations.
	 * @tparam T The actual service implementation base class.
	 * 
	 * TODO : maybe rely on type erasure and std::any
	 */
	template<ServiceInterface T>
	class ServiceData final : public IServiceData
	{
		friend class ServiceRegistry;

	public:
		using ServiceInterfaceType = T;

	public:
		virtual ~ServiceData() override;
		virtual std::size_t GetImplementationsCount() const override;

		[[nodiscard]] Earendil::EmptyResult<std::string> RegisterImplementation(T *NewImplementation, Earendil::Plugin::IPlugin *Owner = nullptr);
		[[nodiscard]] Earendil::EmptyResult<std::string> UnregisterImplementation(T *Implementation);
		// [[nodiscard]] Earendil::EmptyResult<std::string> UnregisterAllImplementations(Earendil::Plugin::IPlugin* Owner);

		// Set the preferred implementation explicitely by index, sets UserCachedPreferredImplementation
		void SetPreferredImplementation(std::size_t Index);
		// Set the preferred implementation explicitely by pointer, sets UserCachedPreferredImplementation
		// Must already be registered
		void SetPreferredImplementation(T* Implementation);
		void SetDefaultPreferredImplementation();
		[[nodiscard]] T* GetPreferredImplementation() const;

	public:
		GetPreferredImplementationCallback<T> GetDefaultPreferredImplementation{ nullptr };
		ImplementationRegistryOperationCallback<T> OnImplementationRegistered{ nullptr };
		ImplementationRegistryOperationCallback<T> OnImplementationUnregistered{ nullptr };
		ImplementationRegistryOperationCallback<T> OnPreferredImplementationChanged{ nullptr };

	private:
		// TODO : store smart pointers instead, for better ownership sematics and automatic cleanup/memory management
		std::vector<T*> Implementations;
		T* UserCachedPreferredImplementation{ nullptr };
		T* DefaultCachedPreferredImplementation{ nullptr };
	};

	template<ServiceInterface T>
	inline ServiceData<T>::~ServiceData()
	{
		if (OnImplementationUnregistered)
		{
			for (T *Impl : Implementations)
			{
				ASSERT_N_EQUAL(Impl, nullptr);
				OnImplementationUnregistered(*Impl);
			}
		}
		UserCachedPreferredImplementation = nullptr;
		DefaultCachedPreferredImplementation = nullptr;
	}

	template<ServiceInterface T>
	inline std::size_t ServiceData<T>::GetImplementationsCount() const
	{
		return Implementations.size();
	}

	template<ServiceInterface T>
	inline Earendil::EmptyResult<std::string> ServiceData<T>::RegisterImplementation(T *NewImplementation, Earendil::Plugin::IPlugin *Owner /* = nullptr */)
	{
		// TODO : store owner plugin and allow lazy creation of service instance (through factory)
		ASSERT_N_EQUAL(NewImplementation, nullptr);
		if (std::find(Implementations.begin(), Implementations.end(), NewImplementation) == Implementations.end())
		{
			Implementations.push_back(NewImplementation);

			if (OnImplementationRegistered)
			{
				OnImplementationRegistered(*NewImplementation);
			}

			SetDefaultPreferredImplementation();

			return Earendil::EmptyResult<std::string>{};
		}
		return Earendil::Error<std::string>("Implementation wasn't registered, because it already is.");
	}

	template<ServiceInterface T>
	inline Earendil::EmptyResult<std::string> ServiceData<T>::UnregisterImplementation(T *Implementation)
	{
		if (auto it = std::find(Implementations.cbegin(), Implementations.cend(), Implementation); it != Implementations.cend())
		{
			Implementations.erase(it);

			if (UserCachedPreferredImplementation == Implementation)
			{
				UserCachedPreferredImplementation = nullptr;
			}

			if (DefaultCachedPreferredImplementation == Implementation)
			{
				DefaultCachedPreferredImplementation = nullptr;
			}

			SetDefaultPreferredImplementation();

			if (OnImplementationUnregistered)
			{
				OnImplementationUnregistered(*Implementation);
			}

			return Earendil::EmptyResult<std::string>{};
		}
		else
		{
			return Earendil::Error<std::string>("Iplementation wasn't registered, can not unregister it.");
		}
	}

	template<ServiceInterface T>
	inline void ServiceData<T>::SetPreferredImplementation(std::size_t Index)
	{
		ASSERT(Index < Implementations.size());
		
		T* const new_preferred_implementation{ Implementations[Index] };
		ASSERT_N_EQUAL(new_preferred_implementation, nullptr);

		SetPreferredImplementation(new_preferred_implementation);
	}

	template<ServiceInterface T>
	inline void ServiceData<T>::SetPreferredImplementation(T* Implementation)
	{
		if (Implementation)
		{
			ASSERT_N_EQUAL(std::find(Implementations.cbegin(), Implementations.cend(), Implementation), Implementations.cend());
		}

		if (Implementation != UserCachedPreferredImplementation && OnPreferredImplementationChanged)
		{
			OnPreferredImplementationChanged(*Implementation);
		}
		UserCachedPreferredImplementation = Implementation;
	}

	template<ServiceInterface T>
	inline void ServiceData<T>::SetDefaultPreferredImplementation()
	{
		T* new_preferred_implementation{ nullptr };
		if (GetDefaultPreferredImplementation)
		{
			new_preferred_implementation = GetDefaultPreferredImplementation(Implementations);
		}
		else if (!Implementations.empty())
		{
			new_preferred_implementation = Implementations[0];
		}

		// If changed
		if (UserCachedPreferredImplementation != nullptr || DefaultCachedPreferredImplementation != new_preferred_implementation)
		{

			if (OnPreferredImplementationChanged)
			{
				// TODO : handle case where new_preferred_implementation is nullptr (no implementations available), maybe add a callback for that
				// Instead of passing a reference, pass a pointer that can be nullptr, or add a boolean parameter to the callback to indicate whether the new preferred implementation is valid or not
				OnPreferredImplementationChanged(*new_preferred_implementation);
			}
		}

		UserCachedPreferredImplementation = nullptr;
		DefaultCachedPreferredImplementation = new_preferred_implementation;
	}

	template<ServiceInterface T>
	inline T* ServiceData<T>::GetPreferredImplementation() const
	{
		return UserCachedPreferredImplementation ? UserCachedPreferredImplementation : DefaultCachedPreferredImplementation;
	}
	
	/*template<ServiceInterface T>
	inline Earendil::EmptyResult<std::string> ServiceData<T>::UnregisterAllImplementations(Earendil::Plugin::IPlugin* Owner)
	{
		ASSERT_N_EQUAL(Owner, nullptr);

		std::vector<T*> implementations_to_remove{};

		auto range{ ImplementationsPerPlugin.equal_range(Owner) };
		for (auto& [_, value] : std::ranges::subrange(range.first, range.second)) {
			if (value)
			{
				if (!Implementations.contains(value))
				{
					return Earendil::Error<std::string>(std::format("Found implementation owned by plugin '{}' that is no longer registered.", Owner->GetPluginName()));
				}
				implementations_to_remove.push_back(value);
			}
		}
		
		Implementations.erase(implementations_to_remove.cbegin(), implementations_to_remove.cend());
		// std::multimap
		ImplementationsPerPlugin.erase(Owner);
		for (T* impl : implementations_to_remove)
		{
			if (OnImplementationUnregistered)
			{
				OnImplementationUnregistered(*impl);
			}
			delete impl;
		}
	}*/


}

#endif // EARENDIL_CORE_SERVICE_SERVICE_H
