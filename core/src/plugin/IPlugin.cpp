#include <plugin/IPlugin.h>

#include <common/Asserts.h> // ASSERT_N_EQUAL

using namespace Earendil::Plugin;

const PluginManifest& IPlugin::GetPluginManifest() const
{
	ASSERT_N_EQUAL(ThisPluginManifest, nullptr);
	return *ThisPluginManifest;
}

void IPlugin::EARENDIL_GENERATED_InitializePluginManifest(const PluginManifest *Manifest)
{
	ASSERT_N_EQUAL(Manifest, nullptr);

	if (!ThisPluginManifest)
	{
		ThisPluginManifest = Manifest;
	}
}