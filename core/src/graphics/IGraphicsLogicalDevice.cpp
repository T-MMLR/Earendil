#include <graphics/IGraphicsLogicalDevice.h>

#include <graphics/resources/ResourceManager.h> // ResourceManager

using namespace Earendil::Graphics;

IGraphicsLogicalDevice::IGraphicsLogicalDevice() noexcept : ResourceManagerInstance{ std::make_unique<Resources::ResourceManager>(*this)}
{
}

Resources::ResourceManager& IGraphicsLogicalDevice::GetResourceManager()
{
	return *ResourceManagerInstance.get();
}

const Resources::ResourceManager& IGraphicsLogicalDevice::GetResourceManager() const
{
	return *ResourceManagerInstance.get();
}
