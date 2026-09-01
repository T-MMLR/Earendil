#include <graphics/IGraphicsOutputDevice.h>
#include <graphics/IGraphicsService.h> // IGraphicsService
#include <service/ServiceRegistry.h> // ServiceRegistry

using namespace Earendil::Graphics;

Earendil::Result<DisplayMode, std::string> IGraphicsOutputDevice::GetMatchingSupportedModeBestRefreshRate(std::uint32_t Width, std::uint32_t Height, ResourceFormat Format)
{
	DisplayMode mode
	{
		.Width = Width,
		.Height = Height,
		.Scanline = ScanlineMode::UNKNOWN,
		.RefreshRateRational = { 0, 0 },
		.Format = Format
	};
	return GetMatchingSupportedMode(mode);
}

Earendil::Result<DisplayMode, std::string> Earendil::Graphics::IGraphicsOutputDevice::GetMatchingSupportedModeBestRefreshRate(std::uint32_t Width, std::uint32_t Height, ResourceFormatLayout FormatLayout)
{
	IGraphicsService *const GAL{ Earendil::Service::ServiceRegistry::GetInstance().GetPreferredImplementation<IGraphicsService>() };
	ResourceFormatValueFlags value_type{ ResourceFormatValueFlags::UNORM };
	if (!GAL)
	{
		return Earendil::Error<std::string>("No IGraphicsService implementation found.");
	}
	else
	{
		value_type = GAL->GetBestSupportedSwapchainFormatValue();
	}

	DisplayMode mode
	{
		.Width = Width,
		.Height = Height,
		.Scanline = ScanlineMode::UNKNOWN,
		.RefreshRateRational = { 0, 0 },
		.Format = {.FormatLayout = FormatLayout, .ValueType = value_type },
	};
	return GetMatchingSupportedMode(mode);
}

std::vector<RefreshRate> IGraphicsOutputDevice::GetAvailableRefreshRates(const DisplayMode& Mode) const
{
	ASSERT(Mode.IsResolutionValid());
	// We can ignore Mode.RefreshRate as it can be any value since we are querying

	std::vector<RefreshRate> refresh_rates{};

	for (const auto& available_mode : GetAllSupportedDisplayModes(Mode.Format))
	{
		if (!available_mode.IsRefreshRateValid())
		{
			continue;
		}

		if (Mode.IsCompatible(available_mode))
		{
			refresh_rates.push_back(available_mode.RefreshRateRational);
		}

	}

	return refresh_rates;
}

void IGraphicsOutputDevice::SetDisplayColorimetry(HDRStandard HDRMode)
{
	ASSERT(IsHDRDisplaySupported(HDRMode));

	SetDisplayColorimetry(DisplayColorProperties{ .HDRMode = HDRMode });
}
