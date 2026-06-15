#include <plugin/PluginDescriptor.h>

using namespace Earendil::Plugin;

PluginDescriptor::PluginDescriptor(std::string PluginName, std::string PluginFilePath, int32_t PluginVersion, LibraryHandle PluginPlatformHandle, PluginInstanceFactoryFunction PluginCreateFunction, PluginInstanceDestroyFunction PluginDestroyFunction) : PluginName{ std::move(PluginName) }, PluginFilePath{ std::move(PluginFilePath) }, PluginVersion{ PluginVersion }, PluginPlatformHandle{ PluginPlatformHandle }, PluginCreateFunction{ PluginCreateFunction }, PluginDestroyFunction{ PluginDestroyFunction }, PluginInstance{ nullptr }
{
}

const std::string& Earendil::Plugin::PluginDescriptor::GetPluginName() const
{
	return PluginName;
}

const std::string& Earendil::Plugin::PluginDescriptor::GetPluginFilePath() const
{
	return PluginFilePath;
}

int32_t Earendil::Plugin::PluginDescriptor::GetPluginCompatibilityVersion() const
{
	return PluginVersion;
}

bool Earendil::Plugin::PluginDescriptor::IsLoaded() const
{
	return PluginInstance != nullptr;
}

bool Earendil::Plugin::PluginDescriptor::IsVersionCompatible(std::int32_t ComparisonVersion /*=EARENDIL_VERSION_NUMBER*/)
{
	return ComparisonVersion >= PluginVersion;
}
