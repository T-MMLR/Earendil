#pragma once

#ifndef EARENDIL_CORE_COMMON_VERSION_H
#define EARENDIL_CORE_COMMON_VERSION_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_VERSION_NUMBER
#include <common/EarendilExport.h> // EARENDIL_API

#include <cstdint> // std::uint32_t, std::size_t
#include <array> // std::array
#include <string> // std::string, std::to_string
#include <optional> // std::optional
#include <type_traits> // std::conjunction_v, std::is_convertible
#include <utility> // std::move, std::strong_ordering::equal

namespace Earendil
{
	template<std::size_t N>
	class Version final
	{
	public:
		static const std::size_t NumbersCount{ N };

		Version() = delete;

		constexpr Version(std::array<std::uint32_t, N> VersionNumbers) : VersionNumbers{ VersionNumbers }, CachedFormattedVersion{ std::nullopt }
		{ }

		template<typename... Args>
		requires (sizeof...(Args) == N) && (std::conjunction_v<std::is_convertible<Args, std::uint32_t>...>)
		constexpr Version(Args... Values) : VersionNumbers{ static_cast<std::uint32_t>(Values)...  }, CachedFormattedVersion{ std::nullopt }
		{ }

		[[nodiscard]] constexpr const std::string& ToString() const
		{
			if (!CachedFormattedVersion.has_value())
			{
				std::string formatted{};
				// Around 4 digits for each number + dot separator
				formatted.reserve(N * 5);
				for (std::size_t i{ 0 }; i < N; ++i)
				{
					formatted.append(std::to_string(VersionNumbers[i]));
					if (i < N - 1)
					{
						formatted.append(".");
					}
				}

				CachedFormattedVersion = std::move(formatted);
			}
			return CachedFormattedVersion.value();
		}

		constexpr auto operator<=>(const Version& Other) const
		{
			for (std::size_t i{ 0 }; i < N; ++i)
			{
				if (auto cmp{ VersionNumbers[i] <=> Other.VersionNumbers[i] }; cmp != 0)
				{
					return cmp;
				}
			}
			return std::strong_ordering::equal;
		}
	private:
		std::array<std::uint32_t, N> VersionNumbers;
		mutable std::optional<std::string> CachedFormattedVersion;
	};

	/**
	 * @brief Type used for Earendil API version, using a single number.
	 */
	using EarendilVersion = Earendil::Version<1>;

	/**
	 * @brief Constant that represents the current Earendil version from source (EARENDIL_VERSION_NUMBER).
	 */
	constexpr inline Earendil::EarendilVersion EARENDIL_VERSION{ EARENDIL_VERSION_NUMBER };

}

#endif // EARENDIL_CORE_COMMON_VERSION_H