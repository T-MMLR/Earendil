#include <graphics/ResourceFormat.h>

#include <common/Asserts.h> // ASSERT, ASSERT_COMPILE_TIME
#include <common/Logger.h> // LOG_ERROR_BREAK

constexpr Earendil::Graphics::ResourceFormatInfo::ResourceFormatInfo(ResourceFormat CorrespondingEnum, std::string_view Name, std::uint8_t NumComponents, [[maybe_unused]] ValueTypeFlags TypeCompatibility)
	: FormatEnum{CorrespondingEnum}
	, Name{Name}
	, NumComponents{NumComponents}
	, RuntimeAPIInfo{ std::nullopt }
#if EARENDIL_DEBUG
	, DebugTypeCompatibility{TypeCompatibility}
#endif
{
	ASSERT(NumComponents > 0);
}

bool Earendil::Graphics::ResourceFormatInfo::IsSupported() const
{
	if (RuntimeAPIInfo.has_value())
	{
		return !RuntimeAPIInfo.value().PlatformAPIFormatPerValueType.empty();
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

std::optional<const Earendil::Graphics::ResourceFormatInfo::SupportInfo> Earendil::Graphics::ResourceFormatInfo::GetSupportInfo() const
{
	return RuntimeAPIInfo;
}

void Earendil::Graphics::ResourceFormatInfo::SetSupportInfo(const SupportInfo& SupportInfo)
{
	ASSERT(!IsSupported());
	RuntimeAPIInfo = SupportInfo;
#if defined(EARENDIL_DEBUG)
	// Early test
	if (SupportInfo.TypeCompatibility != DebugTypeCompatibility)
	{
		using Underlying = std::underlying_type_t<ValueTypeFlags>;
		// i goes from 0 to NUM - 1, aka shift power of the last enumerated constant
		for (Underlying i{ 0 }; i < static_cast<Underlying>(ValueTypeFlags::NUM_ValueTypeFlags) - 1; ++i)
		{
			const ValueTypeFlags single_flag{ static_cast<ValueTypeFlags>(1 << i) };
			if (!!(DebugTypeCompatibility & single_flag) && !(SupportInfo.TypeCompatibility & single_flag))
			{
				LOG_ERROR_BREAK(RESOURCE_FORMAT_LOGGER, "The current IGraphicsService has forgotten to set value support for value bit '1 << {}' where it is known to be supporting that value in advance.", i);
			}
		}
	}
#endif
}

void Earendil::Graphics::ResourceFormatInfo::ResetSupportInfo()
{
	RuntimeAPIInfo.reset();
}

bool Earendil::Graphics::ResourceFormatInfo::SupportsValueType(ValueTypeFlags ValueType) const
{
	if (IsSupported())
	{
		const Earendil::Graphics::ResourceFormatInfo::SupportInfo support_info{ GetSupportInfo().value() };
		const bool supports = !!(support_info.TypeCompatibility & ValueType);
		if (supports)
		{
			ASSERT(support_info.PlatformAPIFormatPerValueType.contains(ValueType));
		}
		return supports;
	}
	return false;
}

bool Earendil::Graphics::ResourceFormatInfo::SupportsUsage(ValueTypeFlags ValueType, ResourceFormatUsageFlags Usage) const
{
	if (IsSupported())
	{
		const Earendil::Graphics::ResourceFormatInfo::SupportInfo support_info{ GetSupportInfo().value() };
		auto support_type{ support_info.PlatformAPIFormatPerValueType.find(ValueType) };
		if (support_type != support_info.PlatformAPIFormatPerValueType.end())
		{
			return !!(support_type->second.first & Usage);
		}
	}
	return false;
}

std::optional<std::uint32_t> Earendil::Graphics::ResourceFormatInfo::GetAPIEnumValue(ValueTypeFlags ValueType) const
{
	if (IsSupported())
	{
		const Earendil::Graphics::ResourceFormatInfo::SupportInfo support_info{ GetSupportInfo().value() };
		auto support_type{ support_info.PlatformAPIFormatPerValueType.find(ValueType) };
		if (support_type != support_info.PlatformAPIFormatPerValueType.end())
		{
			return support_type->second.second;
		}
	}
	return std::nullopt;
}

Earendil::Graphics::ResourceFormatInfo::SupportInfo::SupportInfo(std::uint8_t BytesPerBlock, std::uint8_t BlockSizeX, std::uint8_t BlockSizeY, std::uint8_t BlockSizeZ, const std::map<ValueTypeFlags, std::pair<ResourceFormatUsageFlags, std::uint32_t>>& ValueSupport) : BytesPerBlock{BytesPerBlock}, BlockSizeX{BlockSizeX}, BlockSizeY{BlockSizeY}, BlockSizeZ{BlockSizeZ}, PlatformAPIFormatPerValueType{ ValueSupport }
{
	ASSERT(!PlatformAPIFormatPerValueType.empty());
	for (const auto& [value_type, support] : PlatformAPIFormatPerValueType)
	{
		TypeCompatibility |= value_type;
	}
	ASSERT(TypeCompatibility != ValueTypeFlags::UNKNOWN);
}
