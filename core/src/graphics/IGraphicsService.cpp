#include <graphics/IGraphicsService.h>

#include <common/Asserts.h> // 

#include <utility> // std::move

Earendil::Graphics::IGraphicsService::IGraphicsService()
{
	using namespace Earendil::Graphics;

#if defined(EARENDIL_DEBUG)
	// Debug counter for the number of insertions in the array. Should be equal to the array initial size (Earendil::Graphics::ResourceFormat::NUM)
	std::size_t insertions_count{ 0 };
#define DEFINE_FORMAT_INFO(EnumValue, NumComponents, TypeCompatibility) do { ResourceFormats[static_cast<std::size_t>(EnumValue)] = std::move(ResourceFormatInfo((EnumValue), STRINGIFY(EnumValue), (NumComponents), (TypeCompatibility))); insertions_count++; } while(0)
#else
#define DEFINE_FORMAT_INFO(EnumValue, NumComponents, TypeCompatibility) ResourceFormats[static_cast<std::size_t>(EnumValue)] = std::move(ResourceFormatInfo((EnumValue), STRINGIFY(EnumValue), (NumComponents), (TypeCompatibility))
#endif

	//DEFINE_FORMAT_INFO(ResourceFormat::R8, 1, ValueTypeFlags::TYPELESS);
	//DEFINE_FORMAT_INFO(ResourceFormat::R8G8, 2, ValueTypeFlags::TYPELESS);
	//DEFINE_FORMAT_INFO(ResourceFormat::R16, 1, ValueTypeFlags::TYPELESS);
	//DEFINE_FORMAT_INFO(ResourceFormat::BGRA4, 4, ValueTypeFlags::TYPELESS);
	//DEFINE_FORMAT_INFO(ResourceFormat::R32G32, 2, ValueTypeFlags::TYPELESS);
	//DEFINE_FORMAT_INFO(ResourceFormat::R16G16B16, 3, ValueTypeFlags::TYPELESS);
	//DEFINE_FORMAT_INFO(ResourceFormat::R16G16B16A16, 4, ValueTypeFlags::TYPELESS);
	//DEFINE_FORMAT_INFO(ResourceFormat::R32G32B32, 3, ValueTypeFlags::TYPELESS);
	//DEFINE_FORMAT_INFO(ResourceFormat::R32G32B32A32, 4, ValueTypeFlags::TYPELESS);

	DEFINE_FORMAT_INFO(ResourceFormat::R4G4, 2, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::R4G4B4A4, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::B4G4R4A4, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::R5G6B5, 3, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::B5G6R5, 3, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::R5G5B5A1, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::B5G5R5A1, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::A1R5G5B5, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::R8, 1, ValueTypeFlags::UNORM | ValueTypeFlags::SINT | ValueTypeFlags::SNORM | ValueTypeFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R8G8, 2, ValueTypeFlags::UNORM | ValueTypeFlags::SINT | ValueTypeFlags::SNORM | ValueTypeFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R8G8B8, 3, ValueTypeFlags::SRGB | ValueTypeFlags::UINT | ValueTypeFlags::UNORM | ValueTypeFlags::SNORM | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::B8G8R8, 3, ValueTypeFlags::SRGB | ValueTypeFlags::UINT | ValueTypeFlags::UNORM | ValueTypeFlags::SNORM | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R8G8B8A8, 4, ValueTypeFlags::SRGB | ValueTypeFlags::UINT | ValueTypeFlags::UNORM | ValueTypeFlags::SNORM | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::B8G8R8A8, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormat::A8B8G8R8, 4, ValueTypeFlags::SRGB | ValueTypeFlags::UINT | ValueTypeFlags::UNORM | ValueTypeFlags::SNORM | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::A2R10G10B10, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SINT | ValueTypeFlags::SNORM | ValueTypeFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormat::A2B10G10R10, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SINT | ValueTypeFlags::SNORM | ValueTypeFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R16, 1, ValueTypeFlags::FLOAT | ValueTypeFlags::UINT | ValueTypeFlags::UNORM | ValueTypeFlags::SNORM | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R16G16, 2, ValueTypeFlags::FLOAT | ValueTypeFlags::UINT | ValueTypeFlags::UNORM | ValueTypeFlags::SNORM | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R16G16B16, 3, ValueTypeFlags::FLOAT | ValueTypeFlags::UINT | ValueTypeFlags::UNORM | ValueTypeFlags::SNORM | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R16G16B16A16, 4, ValueTypeFlags::FLOAT | ValueTypeFlags::UINT | ValueTypeFlags::UNORM | ValueTypeFlags::SNORM | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R32, 1, ValueTypeFlags::FLOAT | ValueTypeFlags::UINT | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R32G32, 2, ValueTypeFlags::FLOAT | ValueTypeFlags::UINT | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R32G32B32, 3, ValueTypeFlags::FLOAT | ValueTypeFlags::UINT | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R32G32B32A32, 4, ValueTypeFlags::FLOAT | ValueTypeFlags::UINT | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R64, 1, ValueTypeFlags::FLOAT | ValueTypeFlags::UINT | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R64G64, 2, ValueTypeFlags::FLOAT | ValueTypeFlags::UINT | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R64G64B64, 3, ValueTypeFlags::FLOAT | ValueTypeFlags::UINT | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R64G64B64A64, 4, ValueTypeFlags::FLOAT | ValueTypeFlags::UINT | ValueTypeFlags::SINT);
	DEFINE_FORMAT_INFO(ResourceFormat::B10G11R11, 3, ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::E5B9G9R9, 4, ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::D16, 1, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::X8_D24, 2, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::D32, 1, ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::S8, 1, ValueTypeFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormat::D16_S8, 2, ValueTypeFlags::UNORM | ValueTypeFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormat::D24_S8, 2, ValueTypeFlags::UNORM | ValueTypeFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormat::D32_S8, 2, ValueTypeFlags::FLOAT | ValueTypeFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormat::BC1_RGB, 3, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormat::BC1_RGBA, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormat::BC2, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormat::BC3, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormat::BC4, 1, ValueTypeFlags::UNORM | ValueTypeFlags::SNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::BC5, 2, ValueTypeFlags::UNORM | ValueTypeFlags::SNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::BC6H, 3, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::BC7, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormat::ETC2_R8G8B8, 3, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormat::ETC2_R8G8B8A1, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormat::ETC2_R8G8B8A8, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormat::EAC_R11, 1, ValueTypeFlags::UNORM | ValueTypeFlags::SNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::EAC_R11G11, 2, ValueTypeFlags::UNORM | ValueTypeFlags::SNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::ASTC_4x4, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB | ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::ASTC_5x4, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB | ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::ASTC_5x5, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB | ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::ASTC_6x5, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB | ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::ASTC_6x6, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB | ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::ASTC_8x5, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB | ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::ASTC_8x6, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB | ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::ASTC_8x8, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB | ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::ASTC_10x5, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB | ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::ASTC_10x6, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB | ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::ASTC_10x8, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB | ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::ASTC_10x10, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB | ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::ASTC_12x10, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB | ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::ASTC_12x12, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB | ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::G8B8G8R8_422, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::B8G8R8G8_422, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G8_B8_R8_3PLANE_420, 3, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G8_B8R8_2PLANE_420, 3, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G8_B8_R8_3PLANE_422, 3, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G8_B8R8_2PLANE_422, 3, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G8_B8_R8_3PLANE_444, 3, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::R10X6, 2, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::R10X6G10X6, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::R10X6G10X6B10X6A10X6, 8, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G10X6B10X6G10X6R10X6_422, 8, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::B10X6G10X6R10X6G10X6_422, 8, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G10X6_B10X6_R10X6_3PLANE_420, 6, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G10X6_B10X6R10X6_2PLANE_420, 6, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G10X6_B10X6_R10X6_3PLANE_422, 6, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G10X6_B10X6R10X6_2PLANE_422, 6, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G10X6_B10X6_R10X6_3PLANE_444, 6, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::R12X4, 2, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::R12X4G12X4, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::R12X4G12X4B12X4A12X4, 8, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G12X4B12X4G12X4R12X4_422, 8, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::B12X4G12X4R12X4G12X4_422, 8, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G12X4_B12X4_R12X4_3PLANE_420, 6, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G12X4_B12X4R12X4_2PLANE_420, 6, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G12X4_B12X4_R12X4_3PLANE_422, 6, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G12X4_B12X4R12X4_2PLANE_422, 6, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G12X4_B12X4_R12X4_3PLANE_444, 6, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G16B16G16R16_422, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::B16G16R16G16_422, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G16_B16_R16_3PLANE_420, 3, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G16_B16R16_2PLANE_420, 3, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G16_B16_R16_3PLANE_422, 3, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G16_B16R16_2PLANE_422, 3, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G16_B16_R16_3PLANE_444, 3, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G8_B8R8_2PLANE_444, 3, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G10X6_B10X6R10X6_2PLANE_444, 6, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G12X4_B12X4R12X4_2PLANE_444, 6, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G16_B16R16_2PLANE_444, 3, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::A4R4G4B4, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::A4B4G4R4, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::A1B5G5R5, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::A8, 1, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::PVRTC1_2BPP_IMG, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormat::PVRTC1_4BPP_IMG, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormat::PVRTC2_2BPP_IMG, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormat::PVRTC2_4BPP_IMG, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormat::R16G16_SFIXED5_NV, 3, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::R16G16_S10_5_NV, 3, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::R32G8X24, 3, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::D32_FLOAT_S8X24, 3, ValueTypeFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R32_FLOAT_X8X24, 3, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::X32_TYPELESS_G8X24, 3, ValueTypeFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R10G10B10A2, 4, ValueTypeFlags::UNORM | ValueTypeFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R11G11B10, 3, ValueTypeFlags::FLOAT);
	DEFINE_FORMAT_INFO(ResourceFormat::R24G8, 2, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::D24_UNORM_S8, 2, ValueTypeFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R24_UNORM_X8, 2, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::X24_TYPELESS_G8, 2, ValueTypeFlags::UINT);
	DEFINE_FORMAT_INFO(ResourceFormat::R1, 1, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::R9G9B9E5_SHAREDEXP, 4, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::R8G8_B8G8, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::G8R8_G8B8, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::B8G8R8X8, 4, ValueTypeFlags::UNORM | ValueTypeFlags::SRGB);
	DEFINE_FORMAT_INFO(ResourceFormat::R10G10B10_XR_BIAS_A2, 4, ValueTypeFlags::UNORM);
	DEFINE_FORMAT_INFO(ResourceFormat::BC6H_UF16, 3, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::BC6H_SF16, 3, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::AYUV, 4, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::Y410, 4, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::Y416, 4, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::NV12, 2, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::P010, 2, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::P016, 2, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::FORMAT_420_OPAQUE, 3, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::YUY2, 4, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::Y210, 4, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::Y216, 4, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::NV11, 2, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::AI44, 3, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::IA44, 1, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::P8, 1, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::A8P8, 2, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::P208, 3, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::V208, 4, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::V408, 4, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::SAMPLER_FEEDBACK_MIN_MIP_OPAQUE, 1, ValueTypeFlags::UNKNOWN);
	DEFINE_FORMAT_INFO(ResourceFormat::SAMPLER_FEEDBACK_MIP_REGION_USED_OPAQUE, 1, ValueTypeFlags::UNKNOWN);

#undef DEFINE_FORMAT_INFO
	ASSERT_EQUAL_DEBUG(ResourceFormats.size(), insertions_count);
	ASSERT_EQUAL(ResourceFormats.size(), static_cast<std::size_t>(Earendil::Graphics::ResourceFormat::NUM));
}

const Earendil::Graphics::ResourceFormatInfo& Earendil::Graphics::IGraphicsService::GetFormatInfo(Earendil::Graphics::ResourceFormat Format) const
{
	ASSERT(static_cast<std::size_t>(Format) >= 0 && Format < Earendil::Graphics::ResourceFormat::NUM);
	return ResourceFormats[static_cast<std::size_t>(Format)];
}

EARENDIL_API void Earendil::Graphics::IGraphicsService::SetFormatSupport(Earendil::Graphics::ResourceFormat Format, Earendil::Graphics::ResourceFormatInfo::SupportInfo SupportInfo)
{
	ASSERT(static_cast<std::size_t>(Format) >= 0 && Format < Earendil::Graphics::ResourceFormat::NUM);
	Earendil::Graphics::ResourceFormatInfo& Info{ ResourceFormats[static_cast<std::size_t>(Format)] };
	// Calling SetFormatSupport on a format that already has support info is forbidden
	ASSERT(!Info.GetSupportInfo().has_value());
	Info.SetSupportInfo(SupportInfo);
}

EARENDIL_API void Earendil::Graphics::IGraphicsService::ResetAllFormatSupports()
{
	for (ResourceFormatInfo& info : ResourceFormats)
	{
		info.ResetSupportInfo();
	}
}
