#include <graphics/ResourceFormat.h>

#include <common/Asserts.h> // ASSERT, ASSERT_EQUAL, ASSERT_COMPILE_TIME
#include <common/Logger.h> // LOG_ERROR_BREAK

#include <bit> // std::popcount
#include <type_traits> // std::make_unsigned

using namespace Earendil::Graphics;


bool ResourceFormatInfo::IsSupported() const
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

std::optional<const ResourceFormatInfo::SupportInfo> ResourceFormatInfo::GetSupportInfo() const
{
	return RuntimeAPIInfo;
}

void ResourceFormatInfo::SetSupportInfo(const ResourceFormatInfo::SupportInfo& SupportInfo)
{
	ASSERT(!IsSupported());
	RuntimeAPIInfo = SupportInfo;
#if defined(EARENDIL_DEBUG)
	// Early test
	if (SupportInfo.TypeCompatibility != DebugTypeCompatibility)
	{
		using Underlying = std::underlying_type_t<ResourceFormatValueFlags>;
		// i goes from 0 to NUM - 1, aka shift power of the last enumerated constant
		for (Underlying i{ 0 }; i < static_cast<Underlying>(ResourceFormatValueFlags::NUM_ValueTypeFlags) - 1; ++i)
		{
			const ResourceFormatValueFlags single_flag{ static_cast<ResourceFormatValueFlags>(1 << i) };
			if (!!(DebugTypeCompatibility & single_flag) && !(SupportInfo.TypeCompatibility & single_flag))
			{
				LOG_ERROR_BREAK(RESOURCE_FORMAT_LOGGER, "The current IGraphicsService has forgotten to set value support for value bit '1 << {}' where it is known to be supporting that value in advance.", i);
			}
		}
	}
#endif
}

void ResourceFormatInfo::ResetSupportInfo()
{
	RuntimeAPIInfo.reset();
}

bool ResourceFormatInfo::SupportsValueType(ResourceFormatValueFlags ValueType) const
{
	if (IsSupported())
	{
		const ResourceFormatInfo::SupportInfo support_info{ GetSupportInfo().value() };
		const bool supports = !!(support_info.TypeCompatibility & ValueType);
		if (supports)
		{
			ASSERT(support_info.PlatformAPIFormatPerValueType.contains(ValueType));
		}
		return supports;
	}
	return false;
}

bool ResourceFormatInfo::SupportsUsage(ResourceFormatValueFlags ValueType, ResourceFormatUsageFlags Usage) const
{
	if (IsSupported())
	{
		const ResourceFormatInfo::SupportInfo support_info{ GetSupportInfo().value() };
		auto support_type{ support_info.PlatformAPIFormatPerValueType.find(ValueType) };
		if (support_type != support_info.PlatformAPIFormatPerValueType.end())
		{
			return !!(support_type->second.first & Usage);
		}
	}
	return false;
}

std::optional<std::uint32_t> ResourceFormatInfo::GetAPIEnumValue(ResourceFormatValueFlags ValueType) const
{
	// TODO : assert only one flag is set or create a new enum that isn't flags

	// TODO : use IsSingleValueTypeValid instead
	const auto flags_numeric{ static_cast<std::make_unsigned_t<std::underlying_type_t<ResourceFormatValueFlags>>>(ValueType) };
	// std::popcount only supports unsigned types
	const int flags_count{ std::popcount(flags_numeric) };
	ASSERT_EQUAL(flags_count, 1);

	if (IsSupported())
	{
		const ResourceFormatInfo::SupportInfo support_info{ GetSupportInfo().value() };
		auto support_type{ support_info.PlatformAPIFormatPerValueType.find(ValueType) };
		if (support_type != support_info.PlatformAPIFormatPerValueType.end())
		{
			return support_type->second.second;
		}
	}
	return std::nullopt;
}

ResourceFormatInfo::SupportInfo::SupportInfo(std::uint8_t BytesPerBlock, std::uint8_t BlockSizeX, std::uint8_t BlockSizeY, std::uint8_t BlockSizeZ, const std::map<ResourceFormatValueFlags, std::pair<ResourceFormatUsageFlags, std::uint32_t>>& ValueSupport) : BytesPerBlock{BytesPerBlock}, BlockSizeX{BlockSizeX}, BlockSizeY{BlockSizeY}, BlockSizeZ{BlockSizeZ}, PlatformAPIFormatPerValueType{ ValueSupport }
{
	ASSERT(!PlatformAPIFormatPerValueType.empty());
	for (const auto& [value_type, support] : PlatformAPIFormatPerValueType)
	{
		TypeCompatibility |= value_type;
	}
	ASSERT(TypeCompatibility != ResourceFormatValueFlags::UNKNOWN);
}
