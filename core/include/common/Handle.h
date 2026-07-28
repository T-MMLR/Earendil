#pragma once

#ifndef EARENDIL_CORE_COMMON_HANDLE_H
#define EARENDIL_CORE_COMMON_HANDLE_H

#include <cstdint> // std::uint32_t

#include <limits> // std::numeric_limits

namespace Earendil
{

	// https://fabienhure.com/blog/handles-not-shared-ptr/
	// https://floooh.github.io/2018/06/17/handles-vs-pointers.html
	// https://github.com/jlaumon/handle
	// https://github.com/raiko7/HandleForge
	// https://docs.vulkan.org/tutorial/latest/Building_a_Simple_Engine/Engine_Architecture/04_resource_management.html
	// Unreal Engine : FTextureRHIRef for example

	/**
	 * @brief 
	 * @tparam T The underlying resource type.
	 */
	template<typename T>
	class Handle
	{
	public:
		std::uint32_t Index;
		std::uint32_t Generation;

		// 64 bits
		static_assert(sizeof(Handle<T>) == 8);
	};

	template<typename T>
	constexpr Handle<T> INVALID_HANDLE{ std::numeric_limits<decltype(Handle::Index)>::max(), std::numeric_limits<decltype(Handle::Generation)>::max()  };

	
}

#endif // EARENDIL_CORE_COMMON_HANDLE_H