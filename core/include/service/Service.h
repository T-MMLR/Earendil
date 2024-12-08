#pragma once

#ifndef EARENDIL_CORE_SERVICE_SERVICE_H
#define EARENDIL_CORE_SERVICE_SERVICE_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <vector> // std::vector
#include <cstdint> // size_t
#include <string> // std::string
#include <string_view> // std::string_view
#include <algorithm> // std::find

namespace Earendil::Service
{
	class IService
	{
	public:
		virtual ~IService() = default;
	};

	template<typename ImplInterface>
	class Service final : public IService
	{
		friend class ServiceRegistry;

	public:
		virtual ~Service() override;

		[[nodiscard]] static const std::string_view GetServiceUniqueName();

		[[nodiscard]] ImplInterface& GetImplementation();
		
		void RegisterImplementation(ImplInterface *NewImplementation);
		void UnregisterImplementation(const ImplInterface *Implementation);

		[[nodiscard]] ImplInterface& GetImplementationByIndex(std::size_t Index) const;
		[[nodiscard]] std::size_t GetImplementationsCount() const;
	private:
		void OnImplementationRegistered(ImplInterface *NewImplementation) const;
		void OnImplementationUnregistered(ImplInterface *Implementation) const;

	private:
		std::vector<ImplInterface*> Implementations;
	};
	template<typename ImplInterface>
	inline Service<ImplInterface>::~Service()
	{
		for (ImplInterface *Impl : Implementations)
		{
			OnImplementationUnregistered(Impl);
		}
	}

	template<typename ImplInterface>
	inline const std::string_view Service<ImplInterface>::GetServiceUniqueName()
	{
		static_assert(sizeof(ImplInterface) != sizeof(ImplInterface), "GetServiceUniqueName must be specialized.");
		return "";
	}

	template<typename ImplInterface>
	inline ImplInterface& Service<ImplInterface>::GetImplementation()
	{
		static_assert(sizeof(ImplInterface) != sizeof(ImplInterface), "GetImplementation must be specialized.");
		return std::declval<ImplInterface>();
	}

	template<typename ImplInterface>
	inline void Service<ImplInterface>::OnImplementationRegistered(ImplInterface *NewImplementation) const
	{
		// Default implementation, does nothing, can be specialized
	}

	template<typename ImplInterface>
	inline void Service<ImplInterface>::OnImplementationUnregistered(ImplInterface *Implementation) const
	{
		// Default implementation, does nothing, can be specialized
	}

	template<typename ImplInterface>
	inline void Service<ImplInterface>::RegisterImplementation(ImplInterface *NewImplementation)
	{
		if (std::find(Implementations.begin(), Implementations.end(), NewImplementation) == Implementations.end())
		{
			Implementations.push_back(NewImplementation);
			OnImplementationRegistered(NewImplementation);
		}
		// TODO : log error
	}

	template<typename ImplInterface>
	inline void Service<ImplInterface>::UnregisterImplementation(const ImplInterface *Implementation)
	{
		if (auto it = std::find(Implementations.cbegin(), Implementations.cend(), Implementation); it != Implementations.cend())
		{
			Implementations.erase(it);
		}
		// TODO : log error
	}

	template<typename ImplInterface>
	inline ImplInterface &Service<ImplInterface>::GetImplementationByIndex(std::size_t Index) const
	{
		// TODO : check if index is valid
		ImplInterface *Implementation = Implementations[Index];
		if (Implementation)
		{
			return *Implementation;
		}
		else
		{
			// TODO : log error
			return *Implementation;
		}
	}

	template<typename ImplInterface>
	inline std::size_t Service<ImplInterface>::GetImplementationsCount() const
	{
		return Implementations.size();
	}
}

#endif // EARENDIL_CORE_SERVICE_SERVICE_H
