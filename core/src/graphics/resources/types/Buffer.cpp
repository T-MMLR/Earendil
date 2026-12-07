#include <graphics/resources/types/Buffer.h>

#include <common/Asserts.h> // ASSERT

using namespace Earendil::Graphics::Resources;

BufferCreationDesc::BufferCreationDesc(std::string ResourceDebugName) noexcept : BaseCreationDesc{ ResourceDebugName }, SizeInBytes{ 0 }, UsageMask{ std::to_underlying(BufferUsageFlags::BUFFER) }
{
}

BufferCreationDesc::BufferCreationDesc(std::string ResourceDebugName, std::size_t BufferSizeInBytes, std::underlying_type_t<BufferUsageFlags> UsageMask/* = std::to_underlying(BufferUsageFlags::BUFFER)*/) noexcept : BaseCreationDesc{ResourceDebugName}, SizeInBytes{BufferSizeInBytes}, UsageMask{ UsageMask }
{
	ASSERT(SizeInBytes > 0);
	ASSERT(FlagsCount<BufferUsageFlags>(UsageMask) > 0);
}
