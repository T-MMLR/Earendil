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

	DEFINE_FORMAT_INFO(ResourceFormat::R8, 1, ValueTypeFlags::TYPELESS);
	DEFINE_FORMAT_INFO(ResourceFormat::R8G8, 2, ValueTypeFlags::TYPELESS);
	DEFINE_FORMAT_INFO(ResourceFormat::R16, 1, ValueTypeFlags::TYPELESS);
	DEFINE_FORMAT_INFO(ResourceFormat::BGRA4, 4, ValueTypeFlags::TYPELESS);
	DEFINE_FORMAT_INFO(ResourceFormat::R32G32, 2, ValueTypeFlags::TYPELESS);
	DEFINE_FORMAT_INFO(ResourceFormat::R16G16B16, 3, ValueTypeFlags::TYPELESS);
	DEFINE_FORMAT_INFO(ResourceFormat::R16G16B16A16, 4, ValueTypeFlags::TYPELESS);
	DEFINE_FORMAT_INFO(ResourceFormat::R32G32B32, 3, ValueTypeFlags::TYPELESS);
	DEFINE_FORMAT_INFO(ResourceFormat::R32G32B32A32, 4, ValueTypeFlags::TYPELESS);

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
