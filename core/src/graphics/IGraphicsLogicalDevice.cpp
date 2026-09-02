#include <graphics/IGraphicsLogicalDevice.h>

#include <graphics/resources/ResourceManager.h> // ResourceManager

using namespace Earendil::Graphics;

IGraphicsLogicalDevice::IGraphicsLogicalDevice() noexcept : ResourceManagerInstance{ std::make_unique<Resources::ResourceManager>(*this)}
{
	ASSERT_N_EQUAL(ResourceManagerInstance, nullptr);
}

Resources::ResourceManager& IGraphicsLogicalDevice::GetResourceManager()
{
	ASSERT_N_EQUAL(ResourceManagerInstance, nullptr);
	return *ResourceManagerInstance.get();
}

const Resources::ResourceManager& IGraphicsLogicalDevice::GetResourceManager() const
{
	ASSERT_N_EQUAL(ResourceManagerInstance, nullptr);
	return *ResourceManagerInstance.get();
}
