#include "DXGIUtils.h"

#include <common/Asserts.h> // ASSERT_N_EQUAL, UNREACHEABLE
#include <common/Logger.h> // LOG_ERROR_BREAK, LOG_WARN
#include <service/ServiceRegistry.h> // ServiceRegistry

#include "../D3D12GAL.h"
#include "../D3D12GALService.h" // D3D12GALService::GetInstance

#include <utility> // std::to_underlying
#include <format> // std::format

using namespace Earendil::Graphics;
using namespace Earendil::Service;

namespace Earendil::D3D12GAL
{

	DXGI_SWAP_CHAIN_DESC SwapChainCreationSettingsToDXGI(const SwapChainCreationSettings& Settings, Earendil::Graphics::WindowHandle Window)
	{
		DXGI_MODE_DESC mode_desc{ SwapChainCreationSettingsToDXGI_MODE_DESC(Settings) };

		DXGI_SWAP_CHAIN_DESC desc;
		desc.BufferDesc = mode_desc;
		// Default sampler mode, no MSAA
		desc.SampleDesc = DXGI_SAMPLE_DESC(1u, 0u);
		// DXGI_USAGE_BACK_BUFFER is implicit and not mandatory when creating a swap chain
		desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		desc.BufferCount = static_cast<UINT>(Settings.BufferSettings.BufferCount);
		ASSERT(Window);
		desc.OutputWindow = static_cast<HWND>(Window);
		// WINDOWED and FULLSCREEN modes use windowed for our implementation of D3D12 swap chains
		desc.Windowed = Settings.ScreenState != ScreenMode::FULLSCREEN_EXCLUSIVE;
		return desc;
	}

	DXGI_SWAP_CHAIN_DESC1 SwapChainCreationSettingsToDXGI1(const SwapChainCreationSettings& Settings)
	{
		D3D12GALService* instance{ D3D12GALService::GetInstance() };
		ASSERT_N_EQUAL(instance, nullptr);

		const Result<DXGI_FORMAT, std::string> format{ ResourceFormatToDXGI_FORMAT(Settings.BufferSettings.Format, Settings.BufferSettings.ResourceValue) };
		if (format.IsError())
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, format.ErrorValue());
			return {};
		}

		DXGI_SWAP_CHAIN_DESC1 desc;
		desc.Width = static_cast<UINT>(Settings.BufferSettings.Width);
		desc.Height = static_cast<UINT>(Settings.BufferSettings.Height);
		desc.Format = format.ValidValue();
		desc.Stereo = false;
		// Default sampler mode, no MSAA
		desc.SampleDesc = DXGI_SAMPLE_DESC(1u, 0u);
		// TODO : enable other flags based on settings
		// DXGI_USAGE_BACK_BUFFER is implicit and not mandatory when creating a swap chain
		desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		desc.BufferCount = static_cast<UINT>(Settings.BufferSettings.BufferCount);
		desc.Scaling = SwapChainScalingModeToDXGI_SCALING(Settings.Scaling);
		desc.SwapEffect = SwapChainPresentTypeToDXGI_SWAP_EFFECT(Settings.PresentType);
		// Source : https://learn.microsoft.com/en-us/windows/win32/api/dxgi/ne-dxgi-dxgi_swap_effect
		if (desc.BufferCount <= 1 && desc.SwapEffect == DXGI_SWAP_EFFECT_FLIP_DISCARD)
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Can not use swap effect DXGI_SWAP_EFFECT_FLIP_DISCARD with less than 2 buffers.");
			return {};
		}

		if (Settings.Alpha.has_value())
		{
			desc.AlphaMode = SwapChainAlphaModeToDXGI_ALPHA_MODE(Settings.Alpha.value());
		}
		else
		{
			desc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
		}

		desc.Flags = 0;
		if (desc.Flags & DXGI_SWAP_CHAIN_FLAG_HW_PROTECTED && desc.SwapEffect != DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL)
		{
			// Force swap effect, as it is the only one compatible
			desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
			LOG_WARN(::D3D12GAL::D3D12GAL_LOGGER, "Hardware proctection was requested for swap chain with incompatible swap effect, forcing DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL.");
		}
		return desc;
	}

	DXGI_SWAP_CHAIN_FULLSCREEN_DESC SwapChainCreationSettingsToDXGI_SWAP_CHAIN_FULLSCREEN_DESC(const SwapChainCreationSettings& Settings)
	{
		DXGI_SWAP_CHAIN_FULLSCREEN_DESC fullscreen_desc;
		ASSERT(Settings.RefreshRateRational.second > 0);
		fullscreen_desc.RefreshRate = DXGI_RATIONAL(Settings.RefreshRateRational.first, Settings.RefreshRateRational.second);
		fullscreen_desc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
		fullscreen_desc.Scaling = SwapChainScalingModeToDXGI_MODE_SCALING(Settings.Scaling);
		// WINDOWED and FULLSCREEN modes use windowed for our implementation of D3D12 swap chains
		fullscreen_desc.Windowed = Settings.ScreenState != ScreenMode::FULLSCREEN_EXCLUSIVE;
		return fullscreen_desc;
	}

	DXGI_MODE_DESC SwapChainCreationSettingsToDXGI_MODE_DESC(const SwapChainCreationSettings& Settings)
	{
		D3D12GALService* instance{ D3D12GALService::GetInstance() };
		ASSERT_N_EQUAL(instance, nullptr);

		const ResourceFormatInfo& info{ instance->GetFormatInfo(Settings.BufferSettings.Format) };
		if (!info.IsSupported())
		{
			LOG_ERROR_BREAK(::D3D12GAL::D3D12GAL_LOGGER, "Resource format {} not supported for swapchain creation.", info.GetName());
			return {};
		}
		DXGI_MODE_DESC mode_desc;
		mode_desc.Width = static_cast<UINT>(Settings.BufferSettings.Width);
		mode_desc.Height = static_cast<UINT>(Settings.BufferSettings.Height);
		ASSERT(Settings.RefreshRateRational.second > 0);
		mode_desc.RefreshRate = DXGI_RATIONAL(Settings.RefreshRateRational.first, Settings.RefreshRateRational.second);
		ASSERT(info.SupportsValueType(Settings.BufferSettings.ResourceValue));
		mode_desc.Format = static_cast<DXGI_FORMAT>(info.GetAPIEnumValue(Settings.BufferSettings.ResourceValue).value());
		mode_desc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
		mode_desc.Scaling = SwapChainScalingModeToDXGI_MODE_SCALING(Settings.Scaling);
		return mode_desc;
	}

	constexpr DXGI_MODE_SCALING SwapChainScalingModeToDXGI_MODE_SCALING(SwapChainScalingMode Mode)
	{
		switch (Mode)
		{
		case SwapChainScalingMode::NO_STRETCH:
			return DXGI_MODE_SCALING_CENTERED;
		case SwapChainScalingMode::STRETCH_TO_FIT:
			return DXGI_MODE_SCALING_STRETCHED;
		case SwapChainScalingMode::STRETCH_MAINTAIN_ASPECT_RATIO:
			return DXGI_MODE_SCALING_STRETCHED;
		default:
			UNREACHEABLE();
			return DXGI_MODE_SCALING_UNSPECIFIED;
		}
	}

	constexpr ScanlineMode DXGI_MODE_SCANLINE_ORDERToScanlineMode(DXGI_MODE_SCANLINE_ORDER Order)
	{
		switch (Order)
		{
		case DXGI_MODE_SCANLINE_ORDER_LOWER_FIELD_FIRST:
			return ScanlineMode::INTERLACED_LOWER_FIRST;
		case DXGI_MODE_SCANLINE_ORDER_UPPER_FIELD_FIRST:
			return ScanlineMode::INTERLACED_UPPER_FIRST;
		case DXGI_MODE_SCANLINE_ORDER_PROGRESSIVE:
			return ScanlineMode::PROGRESSIVE;
		case DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED:
			return ScanlineMode::UNKNOWN;
		default:
			UNREACHEABLE();
			return ScanlineMode::UNKNOWN;
		}
	}

	DisplayMode DXGI_MODE_DESCToDisplayMode(DXGI_MODE_DESC Desc)
	{
		D3D12GALService* instance{ D3D12GALService::GetInstance() };
		ASSERT_N_EQUAL(instance, nullptr);
		DisplayMode display_mode
		{
			.Width = Desc.Width,
			.Height = Desc.Height,
			.Scanline = DXGI_MODE_SCANLINE_ORDERToScanlineMode(Desc.ScanlineOrdering),
			.RefreshRateRational = {Desc.RefreshRate.Numerator, Desc.RefreshRate.Denominator},
			.Format = instance->GetFormatFromAPIEnumValue(static_cast<std::uint32_t>(Desc.Format)),
			// TODO : scaling
		};
		return display_mode;
	}

	constexpr DXGI_SWAP_EFFECT SwapChainPresentTypeToDXGI_SWAP_EFFECT(SwapChainPresentType PresentType)
	{
		switch (PresentType)
		{
		case SwapChainPresentType::SWAP_BITBLT_DISCARD_BACK:
			return DXGI_SWAP_EFFECT_DISCARD;
		case SwapChainPresentType::SWAP_BITBLT_PERSIST_BACK:
			return DXGI_SWAP_EFFECT_SEQUENTIAL;
		case SwapChainPresentType::SWAP_FLIP_DISCARD_BACK:
			return DXGI_SWAP_EFFECT_FLIP_DISCARD;
		case SwapChainPresentType::SWAP_FLIP_PERSIST_BACK:
			return DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
		default:
			UNREACHEABLE();
			return DXGI_SWAP_EFFECT_FLIP_DISCARD;
		}
	}

	constexpr ::UINT SwapChainCreationFlagsToDXGI_SWAP_CHAIN_FLAG(std::underlying_type_t<SwapChainCreationFlags> Flags)
	{
		::UINT dxgi_flags{ 0u };

		if (Flags & static_cast<std::underlying_type_t<SwapChainCreationFlags>>(SwapChainCreationFlags::ALLOW_TEARING_IF_SUPPORTED))
		{
			dxgi_flags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
		}

		if (Flags & static_cast<std::underlying_type_t<SwapChainCreationFlags>>(SwapChainCreationFlags::NO_FULLSCREEN_ROTATION))
		{
			dxgi_flags |= DXGI_SWAP_CHAIN_FLAG_NONPREROTATED;
		}

		if (Flags & static_cast<std::underlying_type_t<SwapChainCreationFlags>>(SwapChainCreationFlags::ALLOW_CHANGE_FULLSCREEN_STATE))
		{
			dxgi_flags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
		}

		if (Flags & static_cast<std::underlying_type_t<SwapChainCreationFlags>>(SwapChainCreationFlags::USE_HARDWARE_PROTECTION))
		{
			// DXGI_SWAP_CHAIN_FLAG_HW_PROTECTED can only be used with DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL
			dxgi_flags |= DXGI_SWAP_CHAIN_FLAG_RESTRICTED_CONTENT | DXGI_SWAP_CHAIN_FLAG_HW_PROTECTED;
		}

		if (Flags & static_cast<std::underlying_type_t<SwapChainCreationFlags>>(SwapChainCreationFlags::DISALLOW_DUPLICATION))
		{
			dxgi_flags |= DXGI_SWAP_CHAIN_FLAG_DISPLAY_ONLY;
		}

		if (Flags & static_cast<std::underlying_type_t<SwapChainCreationFlags>>(SwapChainCreationFlags::WAIT_FOR_PRESENT))
		{
			dxgi_flags |= DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
		}

		if (Flags & static_cast<std::underlying_type_t<SwapChainCreationFlags>>(SwapChainCreationFlags::OVERLAY))
		{
			dxgi_flags |= DXGI_SWAP_CHAIN_FLAG_FOREGROUND_LAYER;
		}

		return dxgi_flags;
	}

	constexpr DXGI_MODE_ROTATION MonitorRotationToDXGI_MODE_ROTATION(Earendil::Graphics::MonitorRotation Rotation)
	{
		switch (Rotation)
		{
		case Earendil::Graphics::MonitorRotation::ROTATION_IDENTITY:
			return DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_IDENTITY;
		case Earendil::Graphics::MonitorRotation::ROTATION_90_DEG_CLOCKWISE:
			return DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_ROTATE90;
		case Earendil::Graphics::MonitorRotation::ROTATION_180_DEG_CLOCKWISE:
			return DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_ROTATE180;
		case Earendil::Graphics::MonitorRotation::ROTATION_270_DEG_CLOCKWISE:
			return DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_ROTATE270;
		default:
			UNREACHEABLE();
			return DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_IDENTITY;
		}
	}

	constexpr Earendil::Graphics::MonitorRotation DXGI_MODE_ROTATIONToMonitorRotation(DXGI_MODE_ROTATION Rotation)
	{
		switch (Rotation)
		{
		case DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_IDENTITY:
			return Earendil::Graphics::MonitorRotation::ROTATION_IDENTITY;
		case DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_ROTATE90:
			return Earendil::Graphics::MonitorRotation::ROTATION_90_DEG_CLOCKWISE;
		case DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_ROTATE180:
			return Earendil::Graphics::MonitorRotation::ROTATION_180_DEG_CLOCKWISE;
		case DXGI_MODE_ROTATION::DXGI_MODE_ROTATION_ROTATE270:
			return Earendil::Graphics::MonitorRotation::ROTATION_270_DEG_CLOCKWISE;
		default:
			UNREACHEABLE();
			return Earendil::Graphics::MonitorRotation::ROTATION_IDENTITY;
		}
	}

	Result<DXGI_FORMAT, std::string> ResourceFormatToDXGI_FORMAT(Earendil::Graphics::ResourceFormatLayout Format, Earendil::Graphics::ResourceFormatValueFlags ValueType)
	{
		const D3D12GALService *const instance{ D3D12GALService::GetInstance() };
		ASSERT_N_EQUAL(instance, nullptr);

		const ResourceFormatInfo& format_info{ instance->GetFormatInfo(Format) };
		if (!format_info.IsSupported())
		{
			return Error<std::string>{ std::format("Resource format '{}' and value type not supported.", format_info.GetName()) };
		}

		const std::optional<std::uint32_t> opt_dxgi_format{ format_info.GetAPIEnumValue(ValueType) };

		if (!opt_dxgi_format.has_value())
		{
			return Error<std::string>{ std::format("Resource format '{}' and value type are supported by don't have an associated DXGI_FORMAT.", format_info.GetName()) };
		}

		ASSERT(format_info.SupportsValueType(ValueType));

		return Valid<DXGI_FORMAT>{static_cast<DXGI_FORMAT>(opt_dxgi_format.value())};
	}

#if DXGI_MAX_VERSION >= 2

	constexpr DXGI_SCALING SwapChainScalingModeToDXGI_SCALING(SwapChainScalingMode Mode)
	{

		switch (Mode)
		{
		case SwapChainScalingMode::NO_STRETCH:
			return DXGI_SCALING_NONE;
		case SwapChainScalingMode::STRETCH_TO_FIT:
			return DXGI_SCALING_STRETCH;
		case SwapChainScalingMode::STRETCH_MAINTAIN_ASPECT_RATIO:
			return DXGI_SCALING_ASPECT_RATIO_STRETCH;
		default:
			UNREACHEABLE();
			return DXGI_SCALING_NONE;
		}
	}

	constexpr DXGI_ALPHA_MODE SwapChainAlphaModeToDXGI_ALPHA_MODE(SwapChainAlphaMode Mode)
	{
		switch (Mode)
		{
		case SwapChainAlphaMode::PREMULTIPLED:
			return DXGI_ALPHA_MODE_PREMULTIPLIED;
		case SwapChainAlphaMode::ALPHA_BLENDING:
			return DXGI_ALPHA_MODE_STRAIGHT;
		case SwapChainAlphaMode::IGNORE_ALPHA:
			return DXGI_ALPHA_MODE_IGNORE;
		default:
			UNREACHEABLE();
			return DXGI_ALPHA_MODE_UNSPECIFIED;
		}
		return DXGI_ALPHA_MODE();
	}

	DisplayMode DXGI_MODE_DESC1ToDisplayMode(DXGI_MODE_DESC1 Desc)
	{
		D3D12GALService* instance{ D3D12GALService::GetInstance() };
		ASSERT_N_EQUAL(instance, nullptr);
		DisplayMode display_mode
		{
			.Width = Desc.Width,
			.Height = Desc.Height,
			.Scanline = DXGI_MODE_SCANLINE_ORDERToScanlineMode(Desc.ScanlineOrdering),
			.RefreshRateRational = {Desc.RefreshRate.Numerator, Desc.RefreshRate.Denominator},
			.Format = instance->GetFormatFromAPIEnumValue(static_cast<std::uint32_t>(Desc.Format)),
			// TODO : scaling
		};
		return display_mode;
	}

#endif

}
