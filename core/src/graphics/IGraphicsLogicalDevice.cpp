#include <graphics/IGraphicsLogicalDevice.h>

using namespace Earendil::Graphics;

IGraphicsLogicalDevice::IGraphicsLogicalDevice() noexcept : ResourceManagerInstance{ *this }
{
}

Resources::ResourceManager& IGraphicsLogicalDevice::GetResourceManager()
{
	return this->ResourceManagerInstance;
}

const Resources::ResourceManager& IGraphicsLogicalDevice::GetResourceManager() const
{
	return this->ResourceManagerInstance;
}
