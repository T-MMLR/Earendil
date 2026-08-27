#pragma once

#ifndef EARENDIL_CORE_PLUGIN_PLUGIN_DESCRIPTOR_H
#define EARENDIL_CORE_PLUGIN_PLUGIN_DESCRIPTOR_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_VERSION_NUMBER
#include <common/Version.h> // Version
#include <common/Guid.h> // Guid
#include <plugin/CommonPlugin.h> // LibraryHandle, PluginInstanceFactoryFunction
#include <plugin/IPlugin.h> // IPlugin

#include <string> // std::string
#include <cstdint> // std::int32_t

namespace Earendil::Plugin
{
	struct PluginDescriptor final
	{
		friend class PluginManager;

	public:
		EARENDIL_API PluginDescriptor(std::string PluginName, std::string PluginFilePath, int32_t PluginVersion, LibraryHandle PluginPlatformHandle, PluginInstanceFactoryFunction PluginCreateFunction, PluginInstanceDestroyFunction PluginDestroyFunction);

		[[nodiscard]] const std::string& GetPluginName() const;
		[[nodiscard]] const Earendil::Guid& GetPluginID() const;
		[[nodiscard]] const std::string& GetPluginFilePath() const;
		[[nodiscard]] std::int32_t GetPluginCompatibilityVersion() const;
		[[nodiscard]] bool IsLoaded() const;
		[[nodiscard]] bool IsVersionCompatible(std::int32_t ComparisonVersion=EARENDIL_VERSION_NUMBER);
		

	private:
		/**
		 * @brief Plugin's unique name (identifier). Developers should try and make it as unique as possible.
		 * TODO : use GUIDs also.
		*/
		std::string PluginName;
		/**
		 * Derived automatically from PluginName;
		 */
		Earendil::Guid PluginID;
		/**
		 * @brief File path (without extension) to the plugin dynamic library.
		*/
		std::string PluginFilePath;
		/**
		 * @brief The core library version used to compile this plugin. This is used for compatibility detection.
		 * 
		 * TODO : use Earendil::Version
		*/
		std::int32_t PluginVersion;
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