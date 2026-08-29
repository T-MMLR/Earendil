#include <plugin/PluginDescriptor.h>

using namespace Earendil::Plugin;

PluginDescriptor::PluginDescriptor(std::filesystem::path PluginFilePath, const PluginManifest *Manifest, LibraryHandle PluginPlatformHandle, PluginInstanceFactoryFunction PluginCreateFunction, PluginInstanceDestroyFunction PluginDestroyFunction) : PluginName{ Manifest->PluginName }, PluginID{ Manifest->PluginName }, PluginFilePath{ std::move(PluginFilePath) }, PluginPlatformHandle{ PluginPlatformHandle }, PluginCreateFunction{ PluginCreateFunction }, PluginDestroyFunction{ PluginDestroyFunction }, Manifest{ Manifest }, PluginInstance { nullptr }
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

const std::filesystem::path& PluginDescriptor::GetPluginFilePath() const
{
	return PluginFilePath;
}

bool PluginDescriptor::IsLoaded() const
{
	return PluginInstance != nullptr;
}

PluginState Earendil::Plugin::PluginDescriptor::GetPluginState() const
{
	return IsLoaded() ? PluginState::LOADED : PluginState::REGISTERED;
}

bool PluginDescriptor::IsVersionCompatible(Earendil::EarendilVersion ComparisonVersion/*= Earendil::EARENDIL_VERSION*/) const
{
	return ComparisonVersion >= Manifest->PluginCompatibleVersion;
}

const PluginManifest& PluginDescriptor::GetManifest() const
{
	return *Manifest;
}
