#pragma once

#ifndef EARENDIL_CORE_COMMON_HANDLE_H
#define EARENDIL_CORE_COMMON_HANDLE_H

#include <cstdint> // std::uint32_t, std::uint64_t

#include <limits> // std::numeric_limits
#include <functional> // std::hash

namespace Earendil
{

	// https://fabienhure.com/blog/handles-not-shared-ptr/
	// https://floooh.github.io/2018/06/17/handles-vs-pointers.html
	// https://github.com/jlaumon/handle
	// https://github.com/raiko7/HandleForge
	// https://docs.vulkan.org/tutorial/latest/Building_a_Simple_Engine/Engine_Architecture/04_resource_management.html
	// Unreal Engine : FTextureRHIRef for example

	// Stupid hack to avoid windows's max macro being called here...
	// Invalid values for Index and Generation. Valid values are strictly inferior.
	constexpr std::uint32_t INVALID_HANDLE_NUMBER{ (std::numeric_limits<std::uint32_t>::max)() };

	/**
	 * @brief Generic type for a handle, mostly used for graphics resources.
	 */
	class Handle
	{
	private:
		std::uint32_t Index{ INVALID_HANDLE_NUMBER };
		std::uint32_t Generation{ INVALID_HANDLE_NUMBER };

	public:
		explicit constexpr Handle(std::uint32_t Index, std::uint32_t Generation) noexcept : Index{ Index }, Generation{ Generation }
		{
		}

		// static_cast safely truncates
		explicit constexpr Handle(std::uint64_t Encoded) noexcept : Index{ static_cast<std::uint32_t>(Encoded) }, Generation{ static_cast<std::uint32_t>(Encoded >> 32) }
		{
		}

		constexpr Handle() noexcept = default;

		constexpr bool IsValid() const noexcept
		{
			return Index < INVALID_HANDLE_NUMBER && Generation < INVALID_HANDLE_NUMBER;
		}

		constexpr std::uint32_t GetIndex() const noexcept
		{
			return Index;
		}

		constexpr std::uint32_t GetGeneration() const noexcept
		{
			return Generation;
		}

		constexpr std::size_t GetHash() const noexcept
		{
			return (static_cast<std::size_t>(Generation) << 32) | static_cast<std::size_t>(Index);
		}

		constexpr bool DoGenerationMatch(std::uint32_t GenerationOther) const noexcept
		{
			return GetGeneration() == GenerationOther;
		}

		auto operator<=>(const Earendil::Handle&) const = default;
	};

	// 64 bits
	static_assert(sizeof(Handle) == sizeof(std::uint64_t));

	constexpr Handle INVALID_HANDLE{ INVALID_HANDLE_NUMBER, INVALID_HANDLE_NUMBER };
}

template<>
struct std::hash<Earendil::Handle>
{
	std::size_t operator()(const Earendil::Handle& H) const noexcept
	{
		return H.GetHash();
	}
};

#endif // EARENDIL_CORE_COMMON_HANDLE_H