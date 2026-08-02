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

	constexpr std::uint32_t INVALID_HANDLE_NUMBER{ std::numeric_limits<std::uint32_t>::max() };

	/**
	 * @brief 
	 * @tparam T The underlying resource type.
	 */
	template<typename T>
	class Handle
	{
	public:
		std::uint32_t Index{ INVALID_HANDLE_NUMBER };
		std::uint32_t Generation{ INVALID_HANDLE_NUMBER };

		// 64 bits
		static_assert(sizeof(Handle<T>) == 8);
	};

	template<typename T>
	constexpr Handle<T> INVALID_HANDLE{ INVALID_HANDLE_NUMBER, INVALID_HANDLE_NUMBER };

	
}

#endif // EARENDIL_CORE_COMMON_HANDLE_H