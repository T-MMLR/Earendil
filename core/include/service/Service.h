#pragma once

#ifndef EARENDIL_CORE_SERVICE_SERVICE_H
#define EARENDIL_CORE_SERVICE_SERVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Result.h> // EmptyResult
#include <plugin/IPlugin.h> // IPlugin

#include <vector> // std::vector
#include <cstdint> // size_t
#include <string_view> // std::string_view
#include <algorithm> // std::find
#include <concepts> // std::same_as
#include <functional> // std::function

namespace Earendil::Service
{
	/**
	 * @brief The concept that every service base class must respect :
	 * - Being an abstract type
	 * - Having a static GetServiceUniqueName function (returning an std::string_view)
	 */
	template<typename T>
	concept ServiceInterface = requires
	{
		{ T::GetServiceUniqueName() } -> std::same_as<const std::string_view>;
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

		[[nodiscard]] Earendil::EmptyResult<std::string_view> RegisterImplementation(T *NewImplementation, Earendil::Plugin::IPlugin *Owner = nullptr);
		[[nodiscard]] Earendil::EmptyResult<std::string_view> UnregisterImplementation(T *Implementation);
		// [[nodiscard]] Earendil::EmptyResult<std::string_view> UnregisterAllImplementations(Earendil::Plugin::IPlugin* Owner);

	public:
		GetPreferredImplementationCallback<T> GetPreferredImplementation{ nullptr };
		ImplementationRegistryOperationCallback<T> OnImplementationRegistered{ nullptr };
		ImplementationRegistryOperationCallback<T> OnImplementationUnregistered{ nullptr };

	private:
		std::vector<T*> Implementations;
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
	}

	template<ServiceInterface T>
	inline Earendil::EmptyResult<std::string_view> ServiceData<T>::RegisterImplementation(T *NewImplementation, Earendil::Plugin::IPlugin *Owner /* = nullptr */)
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
			return Earendil::EmptyResult<std::string_view>{};
		}
		return Earendil::Error<std::string_view>("Implementation wasn't registered, because it already is.");
	}

	template<ServiceInterface T>
	inline Earendil::EmptyResult<std::string_view> ServiceData<T>::UnregisterImplementation(T *Implementation)
	{
		if (auto it = std::find(Implementations.cbegin(), Implementations.cend(), Implementation); it != Implementations.cend())
		{
			Implementations.erase(it);
			if (OnImplementationUnregistered)
			{
				OnImplementationUnregistered(*Implementation);
			}
			return Earendil::EmptyResult<std::string_view>{};
		}
		else
		{
			return Earendil::Error<std::string_view>("Implementation wasn't registered, can not unregister it.");
		}
	}
	
	/*template<ServiceInterface T>
	inline Earendil::EmptyResult<std::string_view> ServiceData<T>::UnregisterAllImplementations(Earendil::Plugin::IPlugin* Owner)
	{
		ASSERT_N_EQUAL(Owner, nullptr);

		std::vector<T*> implementations_to_remove{};

		auto range{ ImplementationsPerPlugin.equal_range(Owner) };
		for (auto& [_, value] : std::ranges::subrange(range.first, range.second)) {
			if (value)
			{
				if (!Implementations.contains(value))
				{
					return Earendil::Error<std::string_view>(std::format("Found implementation owned by plugin '{}' that is no longer registered.", Owner->GetPluginName()));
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
