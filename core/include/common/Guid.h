#pragma once

#ifndef EARENDIL_CORE_COMMON_GUID_H
#define EARENDIL_CORE_COMMON_GUID_H

#include <array> // std::array
#include <cstddef> // std::uint32_t, std::uint8_t, std::byte
#include <bit> // std::bit_cast
#include <span> // std::span
#include <string_view> // std::string_view

namespace Earendil
{
	class Guid final
	{
	public:
		constexpr Guid() noexcept = default;

		consteval explicit Guid(std::string_view String) noexcept
		{
			const auto fnv1a32_hash = [](std::string_view str) constexpr -> std::uint32_t
			{
				// See : https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function#FNV_hash_parameters
				// FNV-1a 32-bit offset basis
				std::uint32_t hash{ 2166136261u };
				for (char c : str)
				{
					hash ^= static_cast<std::uint8_t>(c);
					hash *= 16777619u;
				}
				return hash;
			};

			Data[0] = 0xA1B2C3D4 ^ fnv1a32_hash(String);
			Data[1] = 0x11223344 ^ fnv1a32_hash(String);
			Data[2] = 0x55667788 ^ fnv1a32_hash(String);
			Data[3] = 0x99AABBCC ^ fnv1a32_hash(String);
		}

		constexpr std::array<std::uint8_t, 16> ToBytes() const
		{
			return std::bit_cast<std::array<std::uint8_t, 16>>(Data);
		}

		constexpr std::span<const std::byte, 16> ToBytesView() const
		{
			return std::as_bytes(std::span<const std::uint32_t, 4>{ Data });
		}

		constexpr auto operator<=>(const Guid&) const = default;

	private:
		std::array<std::uint32_t, 4> Data{ 0u, 0u, 0u, 0u };
	};
}

#endif // EARENDIL_CORE_COMMON_GUID_H