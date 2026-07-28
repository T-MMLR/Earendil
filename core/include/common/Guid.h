#pragma once

#ifndef EARENDIL_CORE_COMMON_GUID_H
#define EARENDIL_CORE_COMMON_GUID_H

#include <common/Hash.h>

#include <array> // std::array
#include <cstddef> // std::uint32_t, std::uint8_t, std::byte
#include <bit> // std::bit_cast
#include <span> // std::span
#include <string_view> // std::string_view

namespace Earendil
{
	/**
	 * @brief This is a simple utility class for representing a 128 bits UUID/GUID.
	 * 
	 * Actually, this doesn't really follow ISO 9834-8:2008.
	 * 
	 * It's just meant to be a 128 bits ID, which can be initialized from a string (by hashing its content).
	 */
	class Guid final
	{
	public:
		consteval Guid() noexcept = default;

		consteval explicit Guid(std::string_view String) noexcept
		{
			Data[0] = 0xA1B2C3D4 ^ FNV1a32Hash(String);
			Data[1] = 0x11223344 ^ FNV1a32Hash(String);
			Data[2] = 0x55667788 ^ FNV1a32Hash(String);
			Data[3] = 0x99AABBCC ^ FNV1a32Hash(String);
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

	namespace Operators
	{
		consteval Earendil::Guid operator"" _guid(const char *String, std::size_t Length) {
			return Earendil::Guid{ std::string_view(String, Length) };
		}
	}
}

#endif // EARENDIL_CORE_COMMON_GUID_H