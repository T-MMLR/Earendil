#include <common/Result.h>
#include <plugin/PluginManager.h>
#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT, ASSERT_EQUAL
#include <common/Logger.h> // LOG_ERROR_BREAK, LOG_WARN, LOG_INFO
#include <common/GeneratedPlatformDefines.h> // EARENDIL_VERSION_NUMBER

#include <string> // std::string, std::string_literals
#include <string_view> // std::string_view
#include <filesystem> // std::filesystem::directory_iterator, std::filesystem::weakly_canonical
#include <format> // std::format
#include <algorithm> // std::find_if
#include <ranges> // std::range::views
#include <utility> // std::move
#include <stack> // std::stack

namespace Earendil
{
	using namespace std::string_literals;
	using namespace Plugin;


	PluginManager::~PluginManager()
	{
		if (!Plugins.empty())
		{
			LOG_ERROR_BREAK(PLUGIN_MANAGER_LOGGER, "Some plugins remain at PluginManagent destruction : please call UnloadAndDestroyAllPlugins and FreeAllPlugins first.");
			UnloadAndDestroyAllPlugins();
			FreeAllPlugins();
		}
	}

	EmptyResult<std::string> PluginManager::AddPluginSearchPath(const std::string& PathDirectory)
	{
		if (PathDirectory.empty())
		{
			return Error("Empty directory path."s);
		}

		std::filesystem::path directory_path{ std::filesystem::weakly_canonical(PathDirectory) };
		std::ignore = directory_path.make_preferred();

		if (!std::filesystem::exists(directory_path))
		{
			return Error(std::format("Path '{}' is doesn't point to a valid path.", PathDirectory));
		}

		if (!std::filesystem::is_directory(directory_path))
		{
			return Error(std::format("Path '{}' is not a directory.", PathDirectory));
		}

		auto [it, inserted] = PluginSearchPaths.insert(std::move(directory_path));
		if (!inserted)
		{
			return Error(std::format("Could not add path '{}' to the plugin search paths, maybe it is a duplicate.", PathDirectory));
		}
		return {};
	}

	void PluginManager::Initialize()
	{
		// Add ExtraPluginDirectories to the list of searched directories paths
		DiscoverAllPlugins();

		LOG_INFO(PLUGIN_MANAGER_LOGGER, "Discovered {} plugins. Building dependency graph before loading...", Plugins.size());

		// Build dependency graph using DFS, using iteration instead of recursion (std::stack)

		// Root plugins : the non loaded (which should the state of all plugins) that have InitializeOnRegister == true
		std::set<PluginDescriptor*> root_plugins{ GetInitializeOnRegisterPlugins() };

		LOG_INFO(PLUGIN_MANAGER_LOGGER, "List of plugins that have InitializeOnRegister to true (root plugins) :");
		for (PluginDescriptor *root_plugin : root_plugins)
		{
			LOG_INFO(PLUGIN_MANAGER_LOGGER, "- {}", root_plugin->GetPluginName());
		}

		InitializePluginAndDependencies(root_plugins);
	}

	EmptyResult<std::string> PluginManager::RegisterPluginByPath(const std::filesystem::path& PluginPath)
	{
		// TODO : ensure that plugin isn't already loaded
		std::string plugin_path_str{ PluginPath.string() };
		const Result<LibraryHandle, std::string> plugin_result{ PlatformLoadLibrary(plugin_path_str, true)};
		if (plugin_result.IsError())
		{
			return Error(std::format("Could not load library at path {} : '{}'.", plugin_path_str, plugin_result.ErrorValue()));
		}
		else
		{
			LibraryHandle plugin_handle{ plugin_result.ValidValue() };
			ASSERT_N_EQUAL(plugin_handle, nullptr);

			// First, try to get the PluginManifest symbol, which is new way of getting plugin information
			const Result<LibrarySymbolHandle, std::string> manifest_variable_symbol_result{ PlatformFindLibrarySymbol(plugin_handle, EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_VARIABLE_STR) };
			// In case of error, ignore, the new method is not supported, we can always fallback to the old one
			if (manifest_variable_symbol_result.IsError())
			{
				return Error(std::format("Could not find manifest '{}' symbol for plugin at path {} : '{}'. Consider recompiling the plugin.", EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_VARIABLE_STR, plugin_path_str, manifest_variable_symbol_result.ErrorValue()));
			}

			const PluginManifest *const manifest{ static_cast<const PluginManifest*>(manifest_variable_symbol_result.ValidValue()) };
			ASSERT_N_EQUAL(manifest, nullptr);

			// Check for version compatibility as early as possible
			if (manifest->PluginCompatibleVersion > EARENDIL_VERSION)
			{
				// Unload library and return
				std::ignore = PlatformFreeLibrary(plugin_result.ValidValue());
				return Error(std::format("Plugin at path {} was compiled for a more recent version of the software ({}, current : {}).", plugin_path_str, manifest->PluginCompatibleVersion.ToString(), EARENDIL_VERSION.ToString()));
			}

			if (std::string_view(manifest->PluginName).empty())
			{
				return Error(std::format("Plugin at path {} has an empty name.", plugin_path_str));
			}
			
			if (GetRegisteredPluginByName(manifest->PluginName) != nullptr)
			{
				// Already registered
				return {};
			}


			const Result<LibrarySymbolHandle, std::string> destroy_instance_symbol_result{ PlatformFindLibrarySymbol(plugin_handle, EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY_STR) };
			if (destroy_instance_symbol_result.IsError())
			{
				// Unload library and return
				std::ignore = PlatformFreeLibrary(plugin_result.ValidValue());
				return Error(std::format("Could not find '{}' symbol for plugin {} at path {} : '{}'.", EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY_STR, manifest->PluginName, plugin_path_str, destroy_instance_symbol_result.ErrorValue()));
			}

			const PluginInstanceDestroyFunction plugin_destroy_instance_fn{ (PluginInstanceDestroyFunction)destroy_instance_symbol_result.ValidValue() };
			ASSERT_N_EQUAL(plugin_destroy_instance_fn, nullptr);

			const Result<LibrarySymbolHandle, std::string> create_instance_symbol_result{ PlatformFindLibrarySymbol(plugin_handle, EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY_STR) };
			if (create_instance_symbol_result.IsError())
			{
				// Unload library and return
				std::ignore = PlatformFreeLibrary(plugin_result.ValidValue());
				return Error(std::format("Could not find '{}' symbol for plugin {} at path {} : '{}'.", EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY_STR, manifest->PluginName, plugin_path_str, create_instance_symbol_result.ErrorValue()));
			}

			const PluginInstanceFactoryFunction plugin_create_instance_fn{ (PluginInstanceFactoryFunction) create_instance_symbol_result.ValidValue() };
			ASSERT_N_EQUAL(plugin_create_instance_fn, nullptr);


			// Create PluginDescriptor
			auto&& [it, inserted] = Plugins.try_emplace(manifest->PluginName, PluginPath, manifest, plugin_handle, plugin_create_instance_fn, plugin_destroy_instance_fn);
			if (!inserted)
			{
				return Error("Plugin already loaded."s);
			}

			return {};
		}
	}

	EmptyResult<std::string> PluginManager::RegisterPluginByName(const std::string& PluginName)
	{
		if (PluginName.empty())
		{ 
			return Error("Plugin name is empty."s);
		}

		for (std::filesystem::path& candidate_path : GetPluginCandidateFiles(GetPluginsDefaultDirectory()))
		{
			// Stem : filename without extension
			if (candidate_path.stem() == PluginName)
			{
				return RegisterPluginByPath(candidate_path);
			}
		}

		return Error("No matching plugin file found."s);
	}

	PluginState PluginManager::GetPluginState(const std::string& PluginName) const
	{
		const PluginDescriptor* const plugin_descriptor{ GetRegisteredPluginByName(PluginName) };
		if (!plugin_descriptor)
		{
			return PluginState::NOT_FOUND;
		}

		ASSERT_N_EQUAL(plugin_descriptor->PluginPlatformHandle, nullptr);

		return plugin_descriptor->GetPluginState();
	}

	const PluginDescriptor* PluginManager::GetRegisteredPluginByName(const std::string& PluginName) const
	{
		const auto& it = Plugins.find(PluginName);
		if (it == Plugins.cend())
		{
			return nullptr;
		}

		return &it->second;
	}

	PluginDescriptor* PluginManager::GetRegisteredPluginByName(const std::string& PluginName)
	{
		auto&& it = Plugins.find(PluginName);
		if (it == Plugins.end())
		{
			return nullptr;
		}

		return &it->second;
	}

	PluginDescriptor* Plugin::PluginManager::GetPluginByInstance(const IPlugin& PluginInstance)
	{
		auto&& it = std::find_if(Plugins.begin(), Plugins.end(), [plugin_ptr = &PluginInstance](const std::pair<std::string, PluginDescriptor>& entry) {
			return entry.second.PluginInstance == plugin_ptr;
		});

		if (it == Plugins.end())
		{
			return nullptr;
		}

		return &it->second;
	}

	void PluginManager::UnloadAndDestroyAllPlugins()
	{
		LOG_INFO(PLUGIN_MANAGER_LOGGER, "Unloading {} candidate plugin(s).", Plugins.size());
		for (auto& [plugin_unique_name, plugin_descriptor] : Plugins)
		{
			// The plugin can just be REGISTERED but not loaded. If it is loaded, unload it
			if (plugin_descriptor.GetPluginState() == PluginState::LOADED)
			{
				EmptyResult<std::string> result{ UnloadPlugin(plugin_descriptor) };
				if (result.IsError())
				{
					LOG_ERROR_BREAK(PLUGIN_MANAGER_LOGGER, "{}", result.ErrorValue());
				}
			}
			ASSERT(plugin_descriptor.GetPluginState() == PluginState::UNLOADED || plugin_descriptor.GetPluginState() == PluginState::REGISTERED);
			if (plugin_descriptor.GetPluginState() == PluginState::UNLOADED)
			{
				ASSERT_N_EQUAL(plugin_descriptor.PluginInstance, nullptr);
				EmptyResult<std::string> result{ DestroyPluginInstance(plugin_descriptor) };
				if (result.IsError())
				{
					LOG_ERROR_BREAK(PLUGIN_MANAGER_LOGGER, "{}", result.ErrorValue());
				}
				// Should still be UNLOADED
				ASSERT_EQUAL(plugin_descriptor.GetPluginState(), PluginState::UNLOADED);
			}
			ASSERT_EQUAL(plugin_descriptor.PluginInstance, nullptr);
		}
	}

	void PluginManager::FreeAllPlugins()
	{
		LOG_INFO(PLUGIN_MANAGER_LOGGER, "Freeing {} plugin(s).", Plugins.size());
		for (auto& [plugin_unique_name, plugin_descriptor] : Plugins)
		{
			if (plugin_descriptor.PluginInstance)
			{
				if (plugin_descriptor.GetPluginState() == PluginState::FREED)
				{
					continue;
				}
				ASSERT(plugin_descriptor.GetPluginState() == PluginState::UNLOADED || plugin_descriptor.GetPluginState() == PluginState::REGISTERED);
				ASSERT_EQUAL(plugin_descriptor.PluginInstance, nullptr);

				EmptyResult<std::string> result{ FreePluginLibrary(plugin_descriptor) };
				if (result.IsError())
				{
					LOG_ERROR_BREAK(PLUGIN_MANAGER_LOGGER, "{}", result.ErrorValue());
				}
				ASSERT_EQUAL(plugin_descriptor.GetPluginState(), PluginState::FREED);
			}
		}
		// Clear plugin map, calling the destructor on each PluginDescriptor object. Because they all have their PluginInstance
		// set to nullptr, the destructor won't be called on the IPlugin field.
		Plugins.clear();
	}

	std::size_t PluginManager::GetRegisteredPluginsCount() const
	{
		return Plugins.size();
	}

	void PluginManager::ForEachRegisteredPlugin(PluginVisitor Visitor, void* UserData) const
	{
		ASSERT_N_EQUAL(Visitor, nullptr);

		for (auto& kvp : Plugins)
		{
			Visitor(kvp.second, UserData);
		}
	}

	std::set<PluginDescriptor*> PluginManager::GetPluginsByPredicate(PluginPredicate Predicate, void *UserData /*=nullptr*/)
	{
		ASSERT_N_EQUAL(Predicate, nullptr);

		std::set<PluginDescriptor*> result{};

		for (auto& [plugin_name, descriptor] : Plugins)
		{
			if (Predicate(descriptor, UserData))
			{
				result.insert(&descriptor);
			}
		}

		return result;
	}

	EmptyResult<std::string> PluginManager::LoadPlugin(PluginDescriptor& Descriptor)
	{

		if (Descriptor.GetPluginState() != PluginState::REGISTERED && Descriptor.GetPluginState() != PluginState::UNLOADED)
		{
			return Error("Plugin not in REGISTERED or UNLOADED state."s);
		}

		if (!Descriptor.IsVersionCompatible())
		{
			return Error(std::format("Plugin compiled version {} not compatible with current version {}.", Descriptor.GetManifest().PluginCompatibleVersion.ToString(), EARENDIL_VERSION.ToString()));
		}

		if (!Descriptor.PluginInstance)
		{
			IPlugin *const plugin_instance{ Descriptor.PluginCreateFunction() };
			if (!plugin_instance)
			{
				return Error("Could not create plugin instance using factory function."s);
			}

			Descriptor.PluginInstance = plugin_instance;
		}

		Descriptor.PluginInstance->OnLoad();
		Descriptor.CurrentState = PluginState::LOADED;
		return {};
	}

	EmptyResult<std::string> PluginManager::UnloadPlugin(PluginDescriptor& Descriptor)
	{
		if (!Descriptor.PluginInstance)
		{
			return Error("Plugin instance invalid."s);
		}

		if (Descriptor.GetPluginState() != PluginState::LOADED)
		{
			return Error("Plugin not in LOADED state."s);
		}

		Descriptor.PluginInstance->OnUnload();
		Descriptor.CurrentState = PluginState::UNLOADED;
		return {};
	}

	EmptyResult<std::string> PluginManager::DestroyPluginInstance(PluginDescriptor& Descriptor)
	{
		if (!Descriptor.PluginInstance)
		{
			return Error("Plugin instance invalid."s);
		}

		if (Descriptor.GetPluginState() != PluginState::UNLOADED)
		{
			return Error("Plugin not in UNLOADED state."s);
		}

		// Manually set the unique_ptr to nullptr so that the allocated memory is freed.
		// After PlatformFreeLibrary has been called, the plugin's library has been unloaded from the memory space,
		// which means that when calling Plugins.clear(), we need to make sure that IPlugin's overloaded destructor won't
		// be called afterwards.

		// Cross-DLL boundary deletion risk : don't let DLL create instance with new and delete here in main executable
		// See Microsoft documentation : https://learn.microsoft.com/en-us/cpp/c-runtime-library/potential-errors-passing-crt-objects-across-dll-boundaries?view=msvc-170
		if (Descriptor.PluginDestroyFunction)
		{
			Descriptor.PluginDestroyFunction(Descriptor.PluginInstance);
		}
		else
		{
			LOG_WARN(PLUGIN_MANAGER_LOGGER, "Plugin '{}' doesn't have a destroy function. Deleting plugin instance with main executable's delete operator, which may cause issues if the plugin was allocated with a different allocator.", Descriptor.GetPluginName());
			delete Descriptor.PluginInstance;
		}
		Descriptor.PluginInstance = nullptr;

		return Earendil::EmptyResult<std::string>();
	}
	
	EmptyResult<std::string> PluginManager::FreePluginLibrary(PluginDescriptor& Descriptor)
	{
		if (Descriptor.PluginInstance)
		{
			return Error("Plugin instance is valid, please call DestroyPluginInstance first."s);
		}

		if (Descriptor.GetPluginState() != PluginState::UNLOADED && Descriptor.GetPluginState() != PluginState::REGISTERED)
		{
			return Error("Plugin not in UNLOADED or REGISTERED state."s);
		}

		ASSERT_N_EQUAL(Descriptor.PluginPlatformHandle, nullptr);
		EmptyResult<std::string> result{ PlatformFreeLibrary(Descriptor.PluginPlatformHandle) };
		if (result.IsError())
		{
			LOG_ERROR_BREAK(PLUGIN_MANAGER_LOGGER, "Plugin '{}''s library file could not be freed : '{}'.", Descriptor.GetPluginName(), result.ErrorValue());
		}
		Descriptor.CurrentState = PluginState::FREED;

		return Earendil::EmptyResult<std::string>();
	}

	bool PluginManager::IsCandidatePluginFile(const std::filesystem::path& CandidatePath) const
	{
		if (CandidatePath.empty() || !std::filesystem::is_regular_file(CandidatePath))
		{
			return false;
		}

		// Stem = filename without extension
		if (!CandidatePath.has_stem())
		{
			return false;
		}

		const std::string platform_library_extension{ PlatformGetLibraryExtension() };
		// An platform library extension is provided
		if (CandidatePath.has_extension() && !platform_library_extension.empty())
		{
			std::filesystem::path ext{ CandidatePath.extension() };
			if (ext.string() == platform_library_extension)
			{
				return true;
			}
		}
		// No platform library extension
		else if (platform_library_extension.empty())
		{
			return true;
		}
		return false;
	}

	std::vector<std::filesystem::path> PluginManager::GetPluginCandidateFiles(const std::filesystem::path& Root)
	{
		using namespace std::ranges::views;

		if (Root.empty())
		{
			return {};
		}

		if (Root.empty() || !std::filesystem::is_directory(Root))
		{
			LOG_ERROR_BREAK(PLUGIN_MANAGER_LOGGER, "The search path '{}' is not a directory.", Root.string());
			return {};
		}

		std::vector<std::filesystem::path> candidates{};

		const std::string platform_library_extension{ PlatformGetLibraryExtension() };

		// Iterate recursively on any file/directory within the Root directory
		for (const auto& entry : std::filesystem::recursive_directory_iterator(Root))
		{
			std::filesystem::path canonical_path{ std::filesystem::weakly_canonical(entry.path()) };

			// Skip directories
			if (!std::filesystem::is_regular_file(canonical_path))
			{
				continue;
			}

			if (IsCandidatePluginFile(canonical_path))
			{
				candidates.push_back(canonical_path.make_preferred());
			}
		}

		return candidates;
	}

	std::filesystem::path& PluginManager::GetPluginsDefaultDirectory() const
	{
		static std::filesystem::path cached{};
		if (cached.empty())
		{
			cached = std::filesystem::path{ PLUGINS_DEFAULT_DIRECTORY };
			// Modifies path in-place, replacing any slash with the appropriate separator for this platform
			std::ignore = cached.make_preferred();
			if (!std::filesystem::is_directory(cached))
			{
				LOG_ERROR_BREAK(PLUGIN_MANAGER_LOGGER, "The default plugin search path '{}' is not a directory.", cached.string());
				return cached;
			}
		}

		return cached;
	}

	std::set<PluginDescriptor*> PluginManager::GetPluginsByState(PluginState State)
	{
		// It doesn't make any sense to query the PluginManager for a "not found" plugin among its registered plugins
		ASSERT_N_EQUAL(State, PluginState::NOT_FOUND);

		return GetPluginsByPredicate([](const PluginDescriptor& Plugin, void *UserData) -> bool { return Plugin.GetPluginState() == *static_cast<PluginState*>(UserData); }, static_cast<void*>(&State));
	}

	std::set<PluginDescriptor*> PluginManager::GetInitializeOnRegisterPlugins()
	{
		return GetPluginsByPredicate([](const PluginDescriptor &Plugin, void *UserData) -> bool {
			return Plugin.GetPluginState() == PluginState::REGISTERED && Plugin.GetManifest().InitializeOnRegister; });
	}

	void PluginManager::DiscoverAllPlugins()
	{
		if (!Plugins.empty())
		{
			ASSERT(GetRegisteredPluginsCount() > 0);
			LOG_WARN(PLUGIN_MANAGER_LOGGER, "Called DiscoverAllPlugins when {} plugins are already loaded. Unregistering all first.", GetRegisteredPluginsCount());
			UnloadAndDestroyAllPlugins();
			FreeAllPlugins();
		}
		ASSERT(Plugins.empty());

		std::filesystem::path plugin_search_path{ GetPluginsDefaultDirectory() };
		if (!PluginSearchPaths.contains(plugin_search_path))
		{
			LOG_WARN(PLUGIN_MANAGER_LOGGER, "The plugin default search directory wasn't part of the plugin search paths. Something went wrong during initialization.");
			PluginSearchPaths.insert(plugin_search_path);
		}

		LOG_INFO(PLUGIN_MANAGER_LOGGER, "Searching plugin files (extension : {}) within {}.", PlatformGetLibraryExtension(), std::filesystem::absolute(plugin_search_path).string());

		for (const std::filesystem::path &search_directory : PluginSearchPaths)
		{
			for (std::filesystem::path &candidate_path : GetPluginCandidateFiles(search_directory))
			{
				const EmptyResult<std::string> result{ RegisterPluginByPath(candidate_path) };
				if (result.IsError())
				{
					LOG_WARN(PLUGIN_MANAGER_LOGGER, "Candidate file at path '{}' could not be registered as a plugin : '{}'.", candidate_path.string(), result.ErrorValue());
				}
			}
		}
		// TODO : add an event after all plugins automatically discovered (and those that load automatically are loaded)
	}

	void PluginManager::InitializePluginAndDependencies(std::set<PluginDescriptor*>& RootPlugins)
	{
		// LIFO of plugins added as they are discovered through the dependencies declarations
		std::stack<PluginDescriptor*> plugins_to_visit{};
		// Quick lookup of which plugins are in the stack
		std::set<PluginDescriptor*> in_visit{};
		// Topological sort
		std::set<PluginDescriptor*> visited{};

		// Fix for Linux github CI STDLIB not supporting push_range
#if defined(__cpp_lib_containers_ranges) && __cpp_lib_containers_ranges >= 202202L
		plugins_to_visit.push_range(RootPlugins);
#else
		for (const auto& root_plugin : RootPlugins) {
			plugins_to_visit.push(root_plugin);
		}
#endif

		while (!plugins_to_visit.empty())
		{
			PluginDescriptor *plugin{ plugins_to_visit.top() };
			ASSERT_N_EQUAL(plugin, nullptr);

			// We are exploring a dependency which is an already visited/resolved plugin, skip it
			if (visited.contains(plugin))
			{
				plugins_to_visit.pop();
				continue;
			}

			if (in_visit.contains(plugin))
			{
				// Cycle detected
				LOG_ERROR_BREAK(PLUGIN_MANAGER_LOGGER, "Plugin '{}' has been circularly referenced.", plugin->GetPluginName());
				return;
			}

			// Starting visit
			in_visit.emplace(plugin);

			bool need_to_visit_dependencies{ false };
			for (std::size_t dependency_index{ 0 }; dependency_index < plugin->GetManifest().DependenciesCount; ++dependency_index)
			{
				PluginDependency& dependency{ plugin->GetManifest().Dependencies[dependency_index] };
				PluginDescriptor *dependency_plugin{ GetRegisteredPluginByName(dependency.DependencyName) };
				if (!dependency_plugin && dependency.Requirement == PluginDependency::PluginRequirementType::MANDATORY)
				{
					// TODO : how to handle this error, terminate application or just don't load the plugin
					LOG_ERROR_BREAK(PLUGIN_MANAGER_LOGGER, "Plugin '{}' has mandatory dependency '{}' which wasn't found in the registered plugins.", plugin->GetPluginName(), dependency.DependencyName);
					return;
				}

				// Not already in the stack and not already visited
				if (!visited.contains(dependency_plugin))
				{
					plugins_to_visit.push(dependency_plugin);
					need_to_visit_dependencies = true;
				}
			}

			// plugin is at the top of the stack
			if (!need_to_visit_dependencies)
			{
				ASSERT_EQUAL(plugin, plugins_to_visit.top());
				plugins_to_visit.pop();
				in_visit.erase(plugin);
				visited.emplace(plugin);
			}
		}

		LOG_INFO(PLUGIN_MANAGER_LOGGER, "Built dependency graph topological sort. {} plugin(s) to actually load.", visited.size());
		std::size_t index{ 0 };
		for (PluginDescriptor *plugin : visited)
		{
			LOG_INFO(PLUGIN_MANAGER_LOGGER, "[{}] Plugin {} (InitializeOnRegister = {})", index, plugin->GetPluginName(), plugin->GetManifest().InitializeOnRegister);
			ASSERT_N_EQUAL(plugin->GetPluginState(), PluginState::LOADED);
			EmptyResult<std::string> result{ LoadPlugin(*plugin) };
			if (result.IsError())
			{
				LOG_ERROR_BREAK(PLUGIN_MANAGER_LOGGER, "Plugin '{}' could not be loaded : '{}'.", plugin->GetPluginName(), result.ErrorValue());
				return;
			}
			++index;
		}
	}

}