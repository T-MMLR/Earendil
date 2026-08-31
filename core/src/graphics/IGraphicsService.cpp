#include <graphics/IGraphicsService.h>

#include <common/Asserts.h> // ASSERT_EQUAL, ASSERT
#include <graphics/GraphicsDeviceFeature.h> // GraphicsDeviceFeatures

#include <utility> // std::move

using namespace Earendil::Graphics;

IGraphicsService::IGraphicsService()
{
#if defined(EARENDIL_DEBUG)
	// Debug counter for the number of insertions in the array. Should be equal to the array initial size (Earendil::Graphics::ResourceFormat::NUM)
	std::size_t insertions_count{ 0 };
#define DEFINE_FORMAT_INFO(EnumValue, NumComponents, TypeCompatibility) do { ResourceFormats[static_cast<std::size_t>(EnumValue)] = std::move(ResourceFormatInfo((EnumValue), STRINGIFY(EnumValue), (NumComponents), (TypeCompatibility))); insertions_count++; } while(0)
#else
#define DEFINE_FORMAT_INFO(EnumValue, NumComponents, TypeCompatibility) ResourceFormats[static_cast<std::size_t>(EnumValue)] = std::move(ResourceFormatInfo((EnumValue), STRINGIFY(EnumValue), (NumComponents), (TypeCompatibility)))
#endif

	DEFINE_FORMAT_INFO(ResourceFormatLayout::R4G4, 2, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R4G4B4A4, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::B4G4R4A4, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R5G6B5, 3, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::B5G6R5, 3, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R5G5B5A1, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::B5G5R5A1, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::A1R5G5B5, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R8, 1, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SINT | ResourceFormatValueFlags::SNORM | ResourceFormatValueFlags::UINT/* only on Vulkan : | ValueTypeFlags::SRGB*/);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R8G8, 2, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SINT | ResourceFormatValueFlags::SNORM | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R8G8B8, 3, ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SNORM | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::B8G8R8, 3, ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SNORM | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R8G8B8A8, 4, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SNORM | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::B8G8R8A8, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::A8B8G8R8, 4, ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SNORM | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::A2R10G10B10, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SINT | ResourceFormatValueFlags::SNORM | ResourceFormatValueFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::A2B10G10R10, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SINT | ResourceFormatValueFlags::SNORM | ResourceFormatValueFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R16, 1, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::FLOAT | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SNORM | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R16G16, 2, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::FLOAT | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SNORM | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R16G16B16, 3, ResourceFormatValueFlags::FLOAT | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SNORM | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R16G16B16A16, 4, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::FLOAT | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SNORM | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R32, 1, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::FLOAT | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R32G32, 2, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::FLOAT | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R32G32B32, 3, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::FLOAT | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R32G32B32A32, 4, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::FLOAT | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R64, 1, ResourceFormatValueFlags::FLOAT | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R64G64, 2, ResourceFormatValueFlags::FLOAT | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R64G64B64, 3, ResourceFormatValueFlags::FLOAT | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R64G64B64A64, 4, ResourceFormatValueFlags::FLOAT | ResourceFormatValueFlags::UINT | ResourceFormatValueFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::B10G11R11, 3, ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::E5B9G9R9, 4, ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::D16, 1, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::X8_D24, 2, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::D32, 1, ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::S8, 1, ResourceFormatValueFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::D16_S8, 2, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::D24_S8, 2, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::D32_S8, 2, ResourceFormatValueFlags::FLOAT | ResourceFormatValueFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::BC1_RGB, 3, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::BC1_RGBA, 4, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::BC2, 4, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::BC3, 4, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::BC4, 1, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::BC5, 2, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::BC6H, 3, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::BC7, 4, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ETC2_R8G8B8, 3, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ETC2_R8G8B8A1, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ETC2_R8G8B8A8, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::EAC_R11, 1, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::EAC_R11G11, 2, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ASTC_4x4, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ASTC_5x4, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ASTC_5x5, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ASTC_6x5, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ASTC_6x6, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ASTC_8x5, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ASTC_8x6, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ASTC_8x8, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ASTC_10x5, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ASTC_10x6, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ASTC_10x8, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ASTC_10x10, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ASTC_12x10, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::ASTC_12x12, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB | ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G8B8G8R8_422, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::B8G8R8G8_422, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G8_B8_R8_3PLANE_420, 3, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G8_B8R8_2PLANE_420, 3, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G8_B8_R8_3PLANE_422, 3, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G8_B8R8_2PLANE_422, 3, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G8_B8_R8_3PLANE_444, 3, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R10X6, 2, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R10X6G10X6, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R10X6G10X6B10X6A10X6, 8, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G10X6B10X6G10X6R10X6_422, 8, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::B10X6G10X6R10X6G10X6_422, 8, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G10X6_B10X6_R10X6_3PLANE_420, 6, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G10X6_B10X6R10X6_2PLANE_420, 6, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G10X6_B10X6_R10X6_3PLANE_422, 6, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G10X6_B10X6R10X6_2PLANE_422, 6, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G10X6_B10X6_R10X6_3PLANE_444, 6, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R12X4, 2, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R12X4G12X4, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R12X4G12X4B12X4A12X4, 8, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G12X4B12X4G12X4R12X4_422, 8, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::B12X4G12X4R12X4G12X4_422, 8, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G12X4_B12X4_R12X4_3PLANE_420, 6, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G12X4_B12X4R12X4_2PLANE_420, 6, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G12X4_B12X4_R12X4_3PLANE_422, 6, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G12X4_B12X4R12X4_2PLANE_422, 6, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G12X4_B12X4_R12X4_3PLANE_444, 6, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G16B16G16R16_422, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::B16G16R16G16_422, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G16_B16_R16_3PLANE_420, 3, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G16_B16R16_2PLANE_420, 3, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G16_B16_R16_3PLANE_422, 3, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G16_B16R16_2PLANE_422, 3, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G16_B16_R16_3PLANE_444, 3, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G8_B8R8_2PLANE_444, 3, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G10X6_B10X6R10X6_2PLANE_444, 6, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G12X4_B12X4R12X4_2PLANE_444, 6, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G16_B16R16_2PLANE_444, 3, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::A4R4G4B4, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::A4B4G4R4, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::A1B5G5R5, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::A8, 1, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::PVRTC1_2BPP_IMG, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::PVRTC1_4BPP_IMG, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::PVRTC2_2BPP_IMG, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::PVRTC2_4BPP_IMG, 4, ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R16G16_SFIXED5_NV, 3, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R16G16_S10_5_NV, 3, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R32G8X24, 3, ResourceFormatValueFlags::TYPELESS);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::D32_FLOAT_S8X24, 3, ResourceFormatValueFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R32_FLOAT_X8X24, 3, ResourceFormatValueFlags::TYPELESS);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::X32_TYPELESS_G8X24, 3, ResourceFormatValueFlags::TYPELESS);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R10G10B10A2, 4, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R11G11B10, 3, ResourceFormatValueFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R24G8, 2, ResourceFormatValueFlags::TYPELESS);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::D24_UNORM_S8, 2, ResourceFormatValueFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R24_UNORM_X8, 2, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::X24_TYPELESS_G8, 2, ResourceFormatValueFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R1, 1, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R9G9B9E5_SHAREDEXP, 4, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R8G8_B8G8, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::G8R8_G8B8, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::B8G8R8X8, 4, ResourceFormatValueFlags::TYPELESS | ResourceFormatValueFlags::UNORM | ResourceFormatValueFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::R10G10B10_XR_BIAS_A2, 4, ResourceFormatValueFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::BC6H_UF16, 3, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::BC6H_SF16, 3, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::AYUV, 4, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::Y410, 4, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::Y416, 4, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::NV12, 2, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::P010, 2, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::P016, 2, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::FORMAT_420_OPAQUE, 3, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::YUY2, 4, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::Y210, 4, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::Y216, 4, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::NV11, 2, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::AI44, 3, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::IA44, 1, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::P8, 1, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::A8P8, 2, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::P208, 3, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::V208, 4, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::V408, 4, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::SAMPLER_FEEDBACK_MIN_MIP_OPAQUE, 1, ResourceFormatValueFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormatLayout::SAMPLER_FEEDBACK_MIP_REGION_USED_OPAQUE, 1, ResourceFormatValueFlags::UNKNOWN);

#undef DEFINE_FORMAT_INFO
	ASSERT_EQUAL_DEBUG(ResourceFormats.size(), insertions_count);
	ASSERT_EQUAL(ResourceFormats.size(), static_cast<std::size_t>(ResourceFormatLayout::NUM));
	ASSERT_EQUAL(APIEnumValueToResourceFormat.size(), 0);
}

std::size_t IGraphicsService::GetMaximumSupportedSwapchainBackBuffers() const
{
	std::shared_ptr<IGraphicsDevice> graphics_device{ GetUsedGraphicsDevice() };
	ASSERT_N_EQUAL(graphics_device, nullptr);
	return graphics_device->GetDeviceFeatures().MaxSwapChainBufferCount.GetValue().value_or(std::size_t(0));
}

const ResourceFormatInfo& IGraphicsService::GetFormatInfo(ResourceFormatLayout Format) const
{
	ASSERT(static_cast<std::size_t>(Format) >= 0 && Format < ResourceFormatLayout::NUM);
	return ResourceFormats[static_cast<std::size_t>(Format)];
}

EARENDIL_API ResourceFormat IGraphicsService::GetResourceFormatFromAPIEnumValue(std::uint32_t APIEnumValue) const
{
	return APIEnumValueToResourceFormat.at(APIEnumValue);
}

EARENDIL_API void IGraphicsService::SetFormatSupport(ResourceFormatLayout Format, const ResourceFormatInfo::SupportInfo& SupportInfo)
{
	ASSERT(static_cast<std::size_t>(Format) >= 0 && Format < ResourceFormatLayout::NUM);
	ResourceFormatInfo& Info{ ResourceFormats[static_cast<std::size_t>(Format)] };
	// Calling SetFormatSupport on a format that already has support info is forbidden
	ASSERT(!Info.GetSupportInfo().has_value());
	Info.SetSupportInfo(SupportInfo);
	for (const auto& kvp : SupportInfo.PlatformAPIFormatPerValueType)
	{
		const std::uint32_t api_enum_value{ kvp.second.second };
		const ResourceFormatValueFlags value_type{ kvp.first };
		ASSERT(ResourceFormatHelpers::IsSingleValueTypeValid(value_type));
		// API enum value is not already registered
		ASSERT(!APIEnumValueToResourceFormat.contains(api_enum_value));
		APIEnumValueToResourceFormat[api_enum_value] = std::move(ResourceFormat{
			.FormatLayout = Format,
			.ValueType = value_type
		});
	}
}

EARENDIL_API void IGraphicsService::ResetAllFormatSupports()
{
	for (ResourceFormatInfo& info : ResourceFormats)
	{
		info.ResetSupportInfo();
	}
}
