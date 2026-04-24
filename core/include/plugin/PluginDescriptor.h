#pragma once

#ifndef EARENDIL_CORE_PLUGIN_PLUGIN_DESCRIPTOR_H
#define EARENDIL_CORE_PLUGIN_PLUGIN_DESCRIPTOR_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_VERSION
#include <plugin/CommonPlugin.h> // LibraryHandle, PluginInstanceFactoryFunction
#include <plugin/IPlugin.h> // IPlugin

#include <string> // std::string
#include <cstdint> // int32_t

namespace Earendil::Plugin
{
	struct PluginDescriptor final
	{
		friend class PluginManager;

	public:
		EARENDIL_API PluginDescriptor(std::string PluginName, std::string PluginFilePath, int32_t PluginVersion, LibraryHandle PluginPlatformHandle, PluginInstanceFactoryFunction PluginCreateFunction, PluginInstanceDestroyFunction PluginDestroyFunction);

		[[nodiscard]] const std::string& GetPluginName() const;
		[[nodiscard]] const std::string& GetPluginFilePath() const;
		[[nodiscard]] int32_t GetPluginCompatibilityVersion() const;
		[[nodiscard]] bool IsLoaded() const;
		[[nodiscard]] bool IsVersionCompatible(int32_t ComparisonVersion=EARENDIL_VERSION);
		

	private:
		/**
		 * @brief Plugin's unique name (identifier).
		*/
		std::string PluginName;
		/**
		 * @brief File path (without extension) to the plugin.
		*/
		std::string PluginFilePath;
		/**
		 * @brief The core library version used to compile this plugin. This is used for compatibility detection.
		*/
		int32_t PluginVersion;
		// The following handles are automatically loaded from plugin (OS-specific)
		LibraryHandle PluginPlatformHandle;
		PluginInstanceFactoryFunction PluginCreateFunction;
		PluginInstanceDestroyFunction PluginDestroyFunction;
		/**
		 * @brief Runtime-created plugin instance. After the plugin has been discovered, it can be loaded (optionally, in the future
		 * some plugins will be able to opt-out from automatically loading), therefore calling PluginCreateFunction and storing
		 * the plugin instance in this field. Initially, it is nullptr.
		 */
		IPlugin *PluginInstance;
	};
}

#endif // EARENDIL_CORE_PLUGIN_PLUGIN_DESCRIPTOR_H