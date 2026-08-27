#include <plugin/PluginDescriptor.h>

using namespace Earendil::Plugin;

PluginDescriptor::PluginDescriptor(std::string PluginName, std::string PluginFilePath, int32_t PluginVersion, LibraryHandle PluginPlatformHandle, PluginInstanceFactoryFunction PluginCreateFunction, PluginInstanceDestroyFunction PluginDestroyFunction) : PluginName{ PluginName }, PluginID{ PluginName }, PluginFilePath { std::move(PluginFilePath) }, PluginVersion{ PluginVersion }, PluginPlatformHandle{ PluginPlatformHandle }, PluginCreateFunction{ PluginCreateFunction }, PluginDestroyFunction{ PluginDestroyFunction }, PluginInstance{ nullptr }
{
}

const std::string& PluginDescriptor::GetPluginName() const
{
	return PluginName;
}

const Earendil::Guid& PluginDescriptor::GetPluginID() const
{
	return PluginID;
}

const std::string& PluginDescriptor::GetPluginFilePath() const
{
	return PluginFilePath;
}

std::int32_t PluginDescriptor::GetPluginCompatibilityVersion() const
{
	return PluginVersion;
}

bool PluginDescriptor::IsLoaded() const
{
	return PluginInstance != nullptr;
}

PluginState Earendil::Plugin::PluginDescriptor::GetPluginState() const
{
	return IsLoaded() ? PluginState::LOADED : PluginState::REGISTERED;
}

bool PluginDescriptor::IsVersionCompatible(std::int32_t ComparisonVersion /*=EARENDIL_VERSION_NUMBER*/)
{
	return ComparisonVersion >= PluginVersion;
}
