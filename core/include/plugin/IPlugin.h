#pragma once

#ifndef EARENDIL_CORE_PLUGIN_IPLUGIN_H
#define EARENDIL_CORE_PLUGIN_IPLUGIN_H

#include <common/Asserts.h> // UNREACHABLE
#include <plugin/CommonPlugin.h> // EARENDIL_PLUGIN_SYMBOL_GET_NAME
#include <common/EarendilExport.h> // EARENDIL_API


#include <type_traits> // std::remove_cvref_t
#include <concepts> // std::derived_from
#include <utility> // std::declval
#include <functional> // std::function

namespace Earendil::Plugin
{
	class IPlugin;

	template<typename T>
	concept PluginImplementation = requires
	{
		// TODO : remove
		{ T::EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY() } -> std::same_as<decltype(std::function{ std::declval<Earendil::Plugin::PluginInstanceFactoryFunction()>() })::result_type >;
		{ T::EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY() } -> std::same_as<decltype(std::function{ std::declval<Earendil::Plugin::PluginInstanceDestroyFunction()>() })::result_type >;
		requires std::same_as<std::remove_cvref_t<decltype(T::EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_VARIABLE)>, Earendil::Plugin::PluginManifest>;

		requires std::same_as<decltype(&T::EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY), Earendil::Plugin::PluginInstanceFactoryFunction>;
		requires std::same_as<decltype(&T::EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY), Earendil::Plugin::PluginInstanceDestroyFunction>;
		requires std::same_as<decltype(&T::EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_VARIABLE), Earendil::Plugin::PluginManifest>;
		requires !std::is_abstract_v<T>;
		// std::derived_from checks for public inheritance, while std::is_base_of_v checks for derivated no matter what access specifier
		requires std::derived_from<T, Earendil::Plugin::IPlugin>;
	};

	/**
	 * @brief Lifetime of a plugin :
	 * - Platform Loaded : the module has been loaded by the platform OS (example : for a DLL on Windows, loading the library)
	 * - Discovered : registered in the PluginManager, plugin is identified by its name (string) and associated with a PluginDescriptor instance
	 * - Loaded : IPlugin class instance created (calling PluginDescriptor::PluginCreateFunction) and then calling the IPlugin::OnLoad virtual method
	 * - Unloaded : IPlugin::OnUnload virtual method called, IPlugin class instance destroyed and module unloaded by the platform OS
	 * 
	 * We can safely assume that we manage the lifecycle of a plugin. The module can't be unloaded when crashing, only explicitely on our side.
	 * If the PluginDescriptor::PluginPlatformHandle or PluginDescriptor::PluginInstance are valid, then we can assume that it will stay like that until manual unload.
	 */
	class EARENDIL_API IPlugin
	{
	public:
		// The destructor is public, so that PluginManager can destroy IPlugin instances
		// This is a last resort, as the plugin instance has been created by the dynamic library, it should provide a destroy function.
		// This may violate cross-DLL boundary : https://learn.microsoft.com/en-us/cpp/c-runtime-library/potential-errors-passing-crt-objects-across-dll-boundaries?view=msvc-170
		virtual ~IPlugin() noexcept = default;

		/**
		 * @brief Called when the plugin is loaded (happens only once).
		 * 
		 * Default implementation : does nothing.
		*/
		virtual void OnLoad() noexcept {};

		/**
		 * @brief Called when the plugin is about to be unloaded (happens only once).
		 * 
		 * Default implementation : does nothing.
		*/
		virtual void OnUnload() noexcept {};
		
		// Allows plugin instances to know which plugin they correspond to and use it to query the PluginManager
		const PluginManifest& GetPluginManifest() const;
		


		// Don't call directly, this is only used in the plugin implementation macros
		void EARENDIL_GENERATED_InitializePluginManifest(const PluginManifest *Manifest);
	private:
		const PluginManifest *ThisPluginManifest{ nullptr };
		// TODO(tim) : maybe add support for hot-reload, and add a OnInit method, and a SupportHotLoading method.
	};
}

#endif // EARENDIL_CORE_PLUGIN_PLUGIN_H
