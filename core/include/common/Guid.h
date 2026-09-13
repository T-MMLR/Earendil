#pragma once

#ifndef EARENDIL_CORE_COMMON_GUID_H
#define EARENDIL_CORE_COMMON_GUID_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Hash.h>

#include <array> // std::array
#include <cstdint> // std::uint32_t, std::uint8_t
#include <cstddef> // std::byte, std::size_t
#include <bit> // std::bit_cast
#include <span> // std::span
#include <string_view> // std::string_view
#include <format> // std::format

namespace Earendil
{
	/**
	 * @brief This is a simple utility class for representing a 128 bits UUID/GUID.
	 * 
	 * Actually, this doesn't really follow ISO 9834-8:2008.
	 * 
	 * It's just meant to be a 128 bits ID, which can be initialized from a string (by hashing its content).
	 */
	class EARENDIL_API Guid final
	{
	private:
		std::array<std::uint32_t, 4> Data{ 0u, 0u, 0u, 0u };

	public:
		consteval Guid() noexcept = default;

		constexpr explicit Guid(std::string_view String) noexcept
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

		std::span<const std::byte, 16> ToBytesView() const
		{
			return std::as_bytes(std::span<const std::uint32_t, 4>{ Data });
		}

		// This method is not constexpr as std::format is not constexpr yet (in C++23)
		std::string ToString() const
		{
			return std::format("{:08X}-{:08X}-{:08X}-{:08X}", Data[0], Data[1], Data[2], Data[3]);
		}

		constexpr std::size_t Hash() const
		{
			std::size_t hash{ 0ull };
			auto combine = [&hash](std::uint32_t val) -> void {
				hash ^= static_cast<std::size_t>(val) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
			};

			combine(Data[0]);
			combine(Data[1]);
			combine(Data[2]);
			combine(Data[3]);
			return hash;
		}

		constexpr auto operator<=>(const Guid&) const = default;
	};

	namespace Operators
	{
		consteval Earendil::Guid operator"" _guid(const char *String, std::size_t Length)
		{
			return Earendil::Guid{ std::string_view(String, Length) };
		}
	}
}

// std::hash specialization for GUID, so that it can be used as a key in maps, the equality operator is also provided
namespace std {
	template <>
	struct hash<Earendil::Guid> {
		std::size_t operator()(const Earendil::Guid& g) const
		{
			return g.Hash();
		}
	};
}

#endif // EARENDIL_CORE_COMMON_GUID_H