#include <plugin/PluginDescriptor.h>

#include <common/Asserts.h> // ASSERT_N_EQUAL

using namespace Earendil::Plugin;

PluginDescriptor::PluginDescriptor(std::filesystem::path PluginFilePath, const PluginManifest *Manifest, LibraryHandle PluginPlatformHandle, PluginInstanceFactoryFunction PluginCreateFunction, PluginInstanceDestroyFunction PluginDestroyFunction) : PluginName{ Manifest->PluginName }, PluginID{ Manifest->PluginName }, PluginFilePath{ std::move(PluginFilePath) }, PluginPlatformHandle{ PluginPlatformHandle }, PluginCreateFunction{ PluginCreateFunction }, PluginDestroyFunction{ PluginDestroyFunction }, Manifest{ Manifest }, PluginInstance { nullptr }, CurrentState{ PluginState::REGISTERED }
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
	return CurrentState == PluginState::LOADED;
}

PluginState PluginDescriptor::GetPluginState() const
{
	ASSERT_N_EQUAL(CurrentState, PluginState::NOT_FOUND);
	return CurrentState;
}

bool PluginDescriptor::IsVersionCompatible(Earendil::EarendilVersion ComparisonVersion/*= Earendil::EARENDIL_VERSION*/) const
{
	return ComparisonVersion >= Manifest->PluginCompatibleVersion;
}

const PluginManifest& PluginDescriptor::GetManifest() const
{
	return *Manifest;
}
