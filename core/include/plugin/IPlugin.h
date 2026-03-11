#pragma once

#ifndef EARENDIL_CORE_PLUGIN_IPLUGIN_H
#define EARENDIL_CORE_PLUGIN_IPLUGIN_H

#include <common/EarendilExport.h> // EARENDIL_API
#include "CommonPlugin.h"

namespace Earendil::Plugin
{
	/**
	 * @brief Lifetime of a plugins :
	 * - Platform Loaded : the module has been loaded by the platform OS (example : for a DLL on Windows, loading the library)
	 * - Discovered : registered in the PluginManager, plugin is identified by its name (string) and associated with a PluginDescriptor instance
	 * - Loaded : IPlugin class instance created (calling PluginDescriptor::PluginCreateFunction) and then calling the IPlugin::OnLoad virtual method
	 * - Unloaded : IPlugin::OnUnload virtual method called, IPlugin class instance destroyed and module unloaded by the platform OS
	 */
	class EARENDIL_API IPlugin
	{
	public:
		virtual ~IPlugin() = default;

		/**
		 * @brief Called when the plugin is loaded (happens only once).
		*/
		virtual void OnLoad() {};

		/**
		 * @brief Called when the plugin is about to be unloaded (happens only once).
		*/
		virtual void OnUnload() {};

		// C++23 deducing this feature
		template<typename TSelf>
		const char* GetPluginName([[maybe_unused]] this TSelf&& Self)
		{
			return TSelf::EARENDIL_PLUGIN_SYMBOL_GET_NAME();
		}

		// TODO(tim) : maybe add support for hot-reload, and add a OnInit method, and a SupportHotLoading method.
	};
}

#endif // EARENDIL_CORE_PLUGIN_PLUGIN_H
