#pragma once

#ifndef EARENDIL_CORE_SERVICE_LIFETIME_TOKEN_H
#define EARENDIL_CORE_SERVICE_LIFETIME_TOKEN_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG

#include <functional> // std::function, use std::function_ref in C++26
#include <vector> // std::vector
#include <string> // std::string
#include <variant> // std::variant, std::monostate
#include <memory> // std::shared_ptr

namespace Earendil::Service
{
	/*
	TODO : service auto registry base class


	class D3D12GALService : public IGraphicsService, public ServiceAutoRegistry<D3D12GALService>
	{
		// ...
	};
	
	
	
	*/

	class EARENDIL_API LifetimeToken final
	{
	public:
		using DeletionCallback = std::function<void()>;

		// TODO : maybe make the constructors private and allow instance creation only through the Create methods
		explicit LifetimeToken(std::string DebugName) noexcept;
		explicit LifetimeToken(const void* DebugOwner) noexcept;
		LifetimeToken() noexcept = default;

		~LifetimeToken() noexcept;

		// Disable copy
		LifetimeToken(const LifetimeToken& Other) = delete;
		LifetimeToken& operator=(const LifetimeToken& Other) = delete;

		void AddDeletionCallback(DeletionCallback Callback);

		[[nodiscard]] static std::shared_ptr<LifetimeToken> Create() noexcept;

		template<typename... Args>
		[[nodiscard]] static std::shared_ptr<LifetimeToken> Create(Args&&... args) noexcept
		{
			return std::make_shared<LifetimeToken>(std::forward<Args>(args)...);
		}

	private:
		std::vector<DeletionCallback> DeletionCallbacks{};

#if defined(EARENDIL_DEBUG)
		std::variant<std::monostate,std::string, const void*> DebugInfo{ std::monostate{} };
#endif

	};
}

#endif // EARENDIL_CORE_SERVICE_LIFETIME_TOKEN_H