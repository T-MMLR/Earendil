#include <graphics/ResourceFormat.h>

#include <common/Asserts.h> // ASSERT

constexpr Earendil::Graphics::ResourceFormatInfo::ResourceFormatInfo(ResourceFormat CorrespondingEnum, std::string_view Name, std::uint8_t NumComponents) 
	: FormatEnum{CorrespondingEnum}
	, Name{Name}
	, NumComponents{NumComponents}
	, RuntimeAPIInfo{ std::nullopt }
{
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

Earendil::Graphics::ResourceFormat Earendil::Graphics::ResourceFormatInfo::GetResourceFormat() const
{
	return FormatEnum;
}

const std::string_view Earendil::Graphics::ResourceFormatInfo::GetName() const
{
	return Name;
}

std::uint8_t Earendil::Graphics::ResourceFormatInfo::GetNumComponents() const
{
	return NumComponents;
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
