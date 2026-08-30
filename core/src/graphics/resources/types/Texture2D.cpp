#include <graphics/resources/types/Texture2D.h>

#include <common/Asserts.h> // ASSERT

using namespace Earendil::Graphics::Resources;

Texture2DCreationDesc::Texture2DCreationDesc(std::string ResourceDebugName) noexcept : BaseCreationDesc{ ResourceDebugName }, Format{ INVALID_RESOURCE_FORMAT }, Width{ 0 }, Height{ 0 }, MipLevels { 0 }, ArraySize{ 0 }
{
}

Texture2DCreationDesc::Texture2DCreationDesc(std::string ResourceDebugName, ResourceFormat Format, std::size_t Width, std::size_t Height, std::size_t MipLevels, std::size_t ArraySize /*= 1*/) noexcept : BaseCreationDesc{ ResourceDebugName }, Format{ Format }, Width{ Width }, Height{ Height }, MipLevels { MipLevels }, ArraySize{ ArraySize }
{
	ASSERT(Format.IsValid());
	ASSERT(Width > 0);
	ASSERT(Height > 0);
	ASSERT(MipLevels > 0);
	ASSERT(ArraySize > 0);
}
