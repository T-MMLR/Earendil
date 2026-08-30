#include <graphics/resources/types/Buffer.h>

#include <common/Asserts.h> // ASSERT

using namespace Earendil::Graphics::Resources;

BufferCreationDesc::BufferCreationDesc(std::string ResourceDebugName) noexcept : BaseCreationDesc{ ResourceDebugName }, SizeInBytes{ 0 }
{
}

BufferCreationDesc::BufferCreationDesc(std::string ResourceDebugName, std::size_t BufferSizeInBytes) noexcept : BaseCreationDesc{ ResourceDebugName }, SizeInBytes{ BufferSizeInBytes }
{
	ASSERT(SizeInBytes > 0);
}
