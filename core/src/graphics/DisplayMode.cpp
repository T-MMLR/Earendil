#include <graphics/DisplayMode.h>

#include <format> // std::format

using namespace Earendil::Graphics;

std::string Earendil::Graphics::RefreshRateToString(const RefreshRate& Value, bool IncludeHertzUnit) noexcept
{
	const float refresh_rate{ RefreshRateToFloat(Value) };
	return std::format("{:.3f}{}", refresh_rate, IncludeHertzUnit ? " Hz" : "");
}