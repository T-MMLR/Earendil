#pragma once

#ifndef EARENDIL_CORE_PLUGIN_PLUGIN_MANAGER_H
#define EARENDIL_CORE_PLUGIN_PLUGIN_MANAGER_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Result.h> // EmptyResult
#include <common/event/Event.h> // Event
#include <plugin/CommonPlugin.h>
#include <plugin/PluginDescriptor.h> // PluginDescriptor, PluginState

#include <unordered_map> // std::unordered_map
#include <set> // std::set
#include <string> // std::string
#include <cstddef> // std::size_t
#include <filesystem> // std::filesystem::path
#include <vector> // std::vector

namespace Earendil::Plugin
{
	using PluginVisitor = void(*)(const PluginDescriptor& Descriptor, void* UserData);
	using PluginPredicate = bool(*)(const PluginDescriptor& Descriptor, void* UserData);

	// We can't use EARENDIL_API on the whole class, as it would also expose the std::unordered_map, which is not supported
	// @see https://learn.microsoft.com/en-us/cpp/error-messages/compiler-warnings/compiler-warning-level-1-c4251?view=msvc-170
	class PluginManager final
	{
	public:
		EARENDIL_API ~PluginManager();

		/**
		 * @brief Call before Initialize. Any new plugin search directory added afterwards won't have any effect.
		 * @param PathDirectory A path to a directory.
		 * @return An error if the path doesn't point to a valid directory or if the directory is already in the search paths.
		 */
		[[nodiscard]] EARENDIL_API EmptyResult<std::string> AddPluginSearchPath(const std::string& PathDirectory);
		EARENDIL_API void Initialize();
		
		[[nodiscard]] EARENDIL_API EmptyResult<std::string> RegisterPluginByPath(const std::filesystem::path& PluginPath);
		[[nodiscard]] EARENDIL_API EmptyResult<std::string> RegisterPluginByName(const std::string& PluginName);
		[[nodiscard]] EARENDIL_API PluginState GetPluginState(const std::string& PluginName) const;
		[[nodiscard]] EARENDIL_API const PluginDescriptor* GetRegisteredPluginByName(const std::string& PluginName) const;
		[[nodiscard]] EARENDIL_API PluginDescriptor* GetRegisteredPluginByName(const std::string& PluginName);
		[[nodiscard]] EARENDIL_API PluginDescriptor* GetPluginByInstance(const IPlugin& PluginInstance);
		
		/**
		 * @brief Calls Unload on all plugin instances and sets their state to UNLOADED.
		 */
		EARENDIL_API void UnloadAndDestroyAllPlugins();
		EARENDIL_API void FreeAllPlugins();
		// TODO : add a UnloadPlugin method, and use it in UnloadAllPlugins

		[[nodiscard]] EARENDIL_API std::size_t GetRegisteredPluginsCount() const;
		EARENDIL_API void ForEachRegisteredPlugin(PluginVisitor Visitor, void *UserData) const;
		EARENDIL_API Event<>& GetPluginsDiscoveredEvent();

		// Not exposed through DLL
		[[nodiscard]] std::set<PluginDescriptor*> GetPluginsByPredicate(PluginPredicate Predicate, void *UserData = nullptr);

	private:
		/**
		 * @brief Creates the plugin instance and calls OnLoad
		 * @param Descriptor
		 * @return
		 */
		[[nodiscard]] EARENDIL_API Earendil::EmptyResult<std::string> LoadPlugin(PluginDescriptor& Descriptor);
		[[nodiscard]] EARENDIL_API Earendil::EmptyResult<std::string> UnloadPlugin(PluginDescriptor& Descriptor);
		[[nodiscard]] EARENDIL_API Earendil::EmptyResult<std::string> DestroyPluginInstance(PluginDescriptor& Descriptor);
		[[nodiscard]] EARENDIL_API Earendil::EmptyResult<std::string> FreePluginLibrary(PluginDescriptor& Descriptor);
		[[nodiscard]] bool IsCandidatePluginFile(const std::filesystem::path& CandidatePath) const;
		[[nodiscard]] std::vector<std::filesystem::path> GetPluginCandidateFiles(const std::filesystem::path& Root);
		[[nodiscard]] std::filesystem::path& GetPluginsDefaultDirectory() const;
		[[nodiscard]] std::set<PluginDescriptor*> GetPluginsByState(PluginState State);
		[[nodiscard]] std::set<PluginDescriptor*> GetInitializeOnRegisterPlugins();
		// Discovers and registers plugins
		// Wanted future flow :
		// - When calling DiscoverPlugins -> look in the default directories for candidate plugins but don't load or register anything
		// - Allow code to request explicit plugins by providing file paths, which get added to the list of candidates
		// - Resolution phase : analyze their manifest, exclude those that are not compatible, and keep only those that have auto-load enabled
		// - Register these : get their declared dependencies (plugin names), build a dependency graph. Warn in case of circular dependency or plugin name not found in candidates
		// - Load these : initialize their dependencies and then initialize them
		// This new approach will rely on plugin manifests, which will replace the functions for getting the plugin's name and version
		void DiscoverAllPlugins();
		void InitializePluginAndDependencies(std::set<PluginDescriptor*>& RootPlugins);

	private:
		/**
		 * @brief Stores discovered plugins.
		*/
		std::unordered_map<std::string, PluginDescriptor> Plugins;
		std::set<std::filesystem::path> PluginSearchPaths{ GetPluginsDefaultDirectory() };
		Event<> PluginsDiscoveredEvent;

		static constexpr const char *const PLUGINS_DEFAULT_DIRECTORY{ "./plugins/" };

		static constexpr const char* const PLUGIN_MANAGER_LOGGER{ "LogPlugins" };
	};
}

#endif // EARENDIL_CORE_PLUGIN_PLUGIN_MANAGER_H
