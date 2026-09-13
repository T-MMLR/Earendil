#pragma once

#ifndef EARENDIL_CORE_PLUGIN_PLUGIN_DESCRIPTOR_H
#define EARENDIL_CORE_PLUGIN_PLUGIN_DESCRIPTOR_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_VERSION_NUMBER
#include <common/Version.h> // EarendilVersion, EARENDIL_VERSION
#include <common/Guid.h> // Guid
#include <plugin/CommonPlugin.h> // LibraryHandle, PluginInstanceFactoryFunction
#include <plugin/IPlugin.h> // IPlugin

#include <string> // std::string
#include <cstdint> // std::int32_t, std::uint8_t
#include <filesystem> // std::filesystem::path

namespace Earendil::Plugin
{
	enum class EARENDIL_API PluginState : std::uint8_t
	{
		/**
		 * @brief No plugin with that name is registered in the plugin manager.
		*/
		NOT_FOUND,
		/**
		 * @brief The plugin is found and registered in the plugin manager, but not yet loaded.
		*/
		REGISTERED,
		/**
		 * @brief The plugin is found, registered and loaded in the plugin manager, the plugin class instance has been created. OnLoad has been called on the plugin instance.
		*/
		LOADED,
		/**
		 * @brief The plugin is found, registered and has been loaded. OnUnload has been called on the plugin instance, which still exists
		*/
		UNLOADED,
		/**
		 * @brief The plugin is found, registered and has been loaded. OnUnload has been called on the plugin instance, which has been destroyed and the library released.
		*/
		FREED,
	};

	struct PluginDescriptor final
	{
		friend class PluginManager;

	public:
		EARENDIL_API PluginDescriptor(std::filesystem::path PluginFilePath, const PluginManifest *Manifest, LibraryHandle PluginPlatformHandle, PluginInstanceFactoryFunction PluginCreateFunction, PluginInstanceDestroyFunction PluginDestroyFunction);

		[[nodiscard]] EARENDIL_API const std::string& GetPluginName() const;
		[[nodiscard]] EARENDIL_API const Earendil::Guid& GetPluginID() const;
		[[nodiscard]] EARENDIL_API const std::filesystem::path& GetPluginFilePath() const;
		// This corresponds to the plugin instance being created and OnLoad having being called
		[[nodiscard]] EARENDIL_API bool IsLoaded() const;
		[[nodiscard]] EARENDIL_API PluginState GetPluginState() const;
		[[nodiscard]] EARENDIL_API bool IsVersionCompatible(Earendil::EarendilVersion ComparisonVersion = Earendil::EARENDIL_VERSION) const;
		// In the future, we might want to avoid exposing that implementation detail
		[[nodiscard]] EARENDIL_API const PluginManifest& GetManifest() const;

	private:
		/**
		 * @brief Plugin's unique name (identifier). Developers should try and make it as unique as possible.
		 * This is obtained and cached at initialization from the PluginManifest, for convenience.
		*/
		std::string PluginName;
		/**
		 * Derived automatically from PluginName, at initialization.
		 */
		Earendil::Guid PluginID;
		/**
		 * @brief File path (without extension) to the plugin dynamic library.
		*/
		std::filesystem::path PluginFilePath;
		// The following handles are automatically loaded from plugin (OS-specific)
		LibraryHandle PluginPlatformHandle;
		PluginInstanceFactoryFunction PluginCreateFunction;
		PluginInstanceDestroyFunction PluginDestroyFunction;
		const PluginManifest *Manifest;
		/**
		 * @brief Runtime-created plugin instance. After the plugin has been discovered, it can be loaded (optionally, in the future
		 * some plugins will be able to opt-out from automatically loading), therefore calling PluginCreateFunction and storing
		 * the plugin instance in this field. Initially, it is nullptr.
		 */
		IPlugin *PluginInstance;
		// NOT_FOUND is invalid
		PluginState CurrentState{ PluginState::REGISTERED };
	};
}

#endif // EARENDIL_CORE_PLUGIN_PLUGIN_DESCRIPTOR_H