#pragma once

#ifndef EARENDIL_CORE_COMMON_HASH_H
#define EARENDIL_CORE_COMMON_HASH_H

#include <cstddef> // std::uint64_t, std::uint32_t, std::uint8_t, std::byte
#include <cstdint>
#include <string_view> // std::string_view

namespace Earendil
{
    [[nodiscard]] static constexpr std::uint64_t FNV1a64Hash(std::string_view String) noexcept
	{
		// See : https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function#FNV_hash_parameters
		// FNV-1a 64-bit offset basis
		std::uint64_t hash{ 14695981039346656037ull };
        for (char c : String) {
			hash ^= static_cast<std::uint8_t>(c);
			// FNV-1a 64-bit prime
			hash *= 1099511628211ull;
        }
        return hash;
    }

	[[nodiscard]] static constexpr std::uint32_t FNV1a32Hash(std::string_view String) noexcept
	{
		// See : https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function#FNV_hash_parameters
		// FNV-1a 32-bit offset basis
		std::uint32_t hash{ 2166136261u };
		for (char c : String)
		{
			hash ^= static_cast<std::uint8_t>(c);
			// FNV-1a 32-bit prime
			hash *= 16777619u;
		}
		return hash;
	};

}

#endif // EARENDIL_CORE_COMMON_HASH_H