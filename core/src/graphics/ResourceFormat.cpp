#include <graphics/ResourceFormat.h>

#include <common/Asserts.h> // ASSERT, ASSERT_COMPILE_TIME

constexpr Earendil::Graphics::ResourceFormatInfo::ResourceFormatInfo(ResourceFormat CorrespondingEnum, std::string_view Name, std::uint8_t NumComponents, ValueTypeFlags TypeCompatibility)
	: FormatEnum{CorrespondingEnum}
	, Name{Name}
	, NumComponents{NumComponents}
	, RuntimeAPIInfo{ std::nullopt }
	, TypeCompatibility{TypeCompatibility}
{
	ASSERT(NumComponents > 0);
}

bool Earendil::Graphics::ResourceFormatInfo::IsSupported() const
{
	if (RuntimeAPIInfo.has_value())
	{
		return RuntimeAPIInfo.value().SupportedUsages != Earendil::Graphics::ResourceFormatUsageFlags::FORMAT_UNSUPPORTED;
	}
	else
	{
		return false;
	}
}

constexpr Earendil::Graphics::ResourceFormat Earendil::Graphics::ResourceFormatInfo::GetResourceFormat() const
{
	return FormatEnum;
}

constexpr const std::string_view Earendil::Graphics::ResourceFormatInfo::GetName() const
{
	return Name;
}

constexpr std::uint8_t Earendil::Graphics::ResourceFormatInfo::GetNumComponents() const
{
	return NumComponents;
}

constexpr Earendil::Graphics::ValueTypeFlags Earendil::Graphics::ResourceFormatInfo::GetSupportedValueTypes() const
{
	return TypeCompatibility;
}

const std::optional<const Earendil::Graphics::ResourceFormatInfo::SupportInfo>& Earendil::Graphics::ResourceFormatInfo::GetSupportInfo() const
{
	return RuntimeAPIInfo;
}

void Earendil::Graphics::ResourceFormatInfo::SetSupportInfo(const SupportInfo& SupportInfo)
{
	ASSERT(!IsSupported());
	RuntimeAPIInfo = SupportInfo;
}

void Earendil::Graphics::ResourceFormatInfo::ResetSupportInfo()
{
	RuntimeAPIInfo.reset();
}
