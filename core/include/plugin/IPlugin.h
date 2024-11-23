#pragma once

#ifndef EARENDIL_CORE_PLUGIN_IPLUGIN_H
#define EARENDIL_CORE_PLUGIN_IPLUGIN_H

#include <common/EarendilExport.h> // EARENDIL_API
#include "CommonPlugin.h"

namespace Earendil::Plugin
{
	// EARENDIL_API is applied to all member functions and static data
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

		// TODO(tim) : maybe add support for hot-reload, and add a OnInit method, and a SupportHotLoading method.
	};
}

#endif // EARENDIL_CORE_PLUGIN_PLUGIN_H
