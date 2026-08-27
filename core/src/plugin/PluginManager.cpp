#include <common/Result.h>
#include <plugin/PluginManager.h>
#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT
#include <common/Logger.h> // LOG_ERROR_BREAK, LOG_WARN, LOG_INFO
#include <common/GeneratedPlatformDefines.h> // EARENDIL_VERSION_NUMBER

#include <string> // std::string, std::string_literals
#include <string_view> // std::string_view
#include <filesystem> // std::filesystem::directory_iterator, std::filesystem::weakly_canonical
#include <format> // std::format
#include <algorithm> // std::find_if
#include <ranges> // std::range::views

namespace Earendil
{
	using namespace std::string_literals;
	using namespace Plugin;


	PluginManager::~PluginManager()
	{
		UnloadAllPlugins();
	}

	void PluginManager::DiscoverAllPlugins()
	{
		if (!Plugins.empty())
		{
			ASSERT(GetRegisteredPluginsCount() > 0);
			LOG_WARN(PLUGIN_MANAGER_LOGGER, "Called DiscoverAllPlugins when {} plugins are already loaded. Calling UnloadAllPlugins first.", GetRegisteredPluginsCount());
			UnloadAllPlugins();
		}
		ASSERT(Plugins.empty());

		std::filesystem::path plugin_search_path{ PLUGINS_DEFAULT_DIRECTORY };
		// Modifies path in-place, replacing any slash with the appropriate separator for this platform
		std::ignore = plugin_search_path.make_preferred();
		if (!std::filesystem::is_directory(plugin_search_path))
		{
			LOG_ERROR_BREAK(PLUGIN_MANAGER_LOGGER, "The plugin search path '{}' is not a directory.", plugin_search_path.string());
			return;
		}

		LOG_INFO(PLUGIN_MANAGER_LOGGER, "Searching plugin files (extension : {}) within {}.", PlatformGetLibraryExtension(), std::filesystem::absolute(plugin_search_path).string());

		for (std::filesystem::path& candidate_path : GetPluginCandidateFiles(plugin_search_path))
		{
			const EmptyResult<std::string> result{ RegisterPluginByPath(candidate_path.make_preferred().string()) };
			if (result.IsError())
			{
				LOG_WARN(PLUGIN_MANAGER_LOGGER, "Candidate file at path '{}' could not be registered as a plugin : '{}'.", candidate_path.string(), result.ErrorValue());
			}
		}
		// TODO : implement and handle plugins that need auto-register and those that need to be loaded manually, use PluginSearchPaths
		// TODO : add an event after all plugins automatically discovered (and those that load automatically are loaded)
	}

	EmptyResult<std::string> PluginManager::RegisterPluginByPath(const std::string& PluginPath)
	{
		// TODO : ensure that plugin isn't already loaded
		const Result<LibraryHandle, std::string> plugin_result{ PlatformLoadLibrary(PluginPath, true) };
		if (plugin_result.IsError())
		{
			return Error(std::format("Could not load library at path {} : '{}'.", PluginPath, plugin_result.ErrorValue()));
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
				return Error(std::format("Could not find manifest '{}' symbol for plugin at path {} : '{}'. Consider recompiling the plugin.", EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_VARIABLE_STR, PluginPath, manifest_variable_symbol_result.ErrorValue()));
			}

			const PluginManifest *const manifest{ static_cast<const PluginManifest*>(manifest_variable_symbol_result.ValidValue()) };
			ASSERT_N_EQUAL(manifest, nullptr);

			// Check for version compatibility as early as possible
			if (manifest->PluginCompatibleVersion > EARENDIL_VERSION)
			{
				// Unload library and return
				std::ignore = PlatformFreeLibrary(plugin_result.ValidValue());
				return Error(std::format("Plugin at path {} was compiled for a more recent version of the software ({}, current : {}).", PluginPath, manifest->PluginCompatibleVersion.ToString(), EARENDIL_VERSION.ToString()));
			}

			if (std::string_view(manifest->PluginName).empty())
			{
				return Error(std::format("Plugin at path {} has an empty name.", PluginPath));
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
				return Error(std::format("Could not find '{}' symbol for plugin {} at path {} : '{}'.", EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY_STR, manifest->PluginName, PluginPath, destroy_instance_symbol_result.ErrorValue()));
			}

			const PluginInstanceDestroyFunction plugin_destroy_instance_fn{ (PluginInstanceDestroyFunction)destroy_instance_symbol_result.ValidValue() };
			ASSERT_N_EQUAL(plugin_destroy_instance_fn, nullptr);

			const Result<LibrarySymbolHandle, std::string> create_instance_symbol_result{ PlatformFindLibrarySymbol(plugin_handle, EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY_STR) };
			if (create_instance_symbol_result.IsError())
			{
				// Unload library and return
				std::ignore = PlatformFreeLibrary(plugin_result.ValidValue());
				return Error(std::format("Could not find '{}' symbol for plugin {} at path {} : '{}'.", EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY_STR, manifest->PluginName, PluginPath, create_instance_symbol_result.ErrorValue()));
			}

			const PluginInstanceFactoryFunction plugin_create_instance_fn{ (PluginInstanceFactoryFunction) create_instance_symbol_result.ValidValue() };
			ASSERT_N_EQUAL(plugin_create_instance_fn, nullptr);


			// Create PluginDescriptor
			auto&& [it, inserted] = Plugins.try_emplace(manifest->PluginName, PluginPath, manifest, plugin_handle, plugin_create_instance_fn, plugin_destroy_instance_fn);
			if (!inserted)
			{
				return Error("Plugin already loaded."s);
			}

			// TODO : handle return value
			return LoadPlugin(it->second);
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
				return RegisterPluginByPath(candidate_path.make_preferred().string());
			}
		}

		return Error("No matching plugin file found."s);
	}

	PluginState PluginManager::GetPluginState(const std::string &PluginName) const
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

	EmptyResult<std::string> PluginManager::LoadPlugin(const std::string& PluginName)
	{
		PluginDescriptor* plugin_descriptor{ GetRegisteredPluginByName(PluginName) };
		if (!plugin_descriptor)
		{
			// TODO : maybe try to discover the plugin
			return RegisterPluginByName(PluginName);
		}

		return LoadPlugin(*plugin_descriptor);
	}

	EmptyResult<std::string> PluginManager::LoadPlugin(PluginDescriptor& Descriptor)
	{
		if (Descriptor.PluginInstance)
		{
			return Error("Plugin already loaded."s);
		}

		if (!Descriptor.IsVersionCompatible())
		{
			return Error(std::format("Plugin compiled version {} not compatible with current version {}.", Descriptor.GetManifest().PluginCompatibleVersion.ToString(), EARENDIL_VERSION.ToString()));
		}

		IPlugin *const plugin_instance{ Descriptor.PluginCreateFunction() };
		if (!plugin_instance)
		{
			return Error("Could not create plugin instance using factory function."s);
		}

		Descriptor.PluginInstance = plugin_instance;
		Descriptor.PluginInstance->OnLoad();
		return EmptyResult<std::string>{};
	}

	void PluginManager::UnloadAllPlugins()
	{
		for (auto& [plugin_unique_name, plugin_descriptor] : Plugins)
		{
			if (plugin_descriptor.PluginInstance)
			{
				plugin_descriptor.PluginInstance->OnUnload();
				// Manually set the unique_ptr to nullptr so that the allocated memory is freed.
				// After PlatformFreeLibrary has been called, the plugin's library has been unloaded from the memory space,
				// which means that when calling Plugins.clear(), we need to make sure that IPlugin's overloaded destructor won't
				// be called afterwards.

				// Cross-DLL boundary deletion risk : don't let DLL create instance with new and delete here in main executable
				// See Microsoft documentation : https://learn.microsoft.com/en-us/cpp/c-runtime-library/potential-errors-passing-crt-objects-across-dll-boundaries?view=msvc-170
				if (plugin_descriptor.PluginDestroyFunction)
				{
					plugin_descriptor.PluginDestroyFunction(plugin_descriptor.PluginInstance);
				}
				else
				{
					LOG_WARN(PLUGIN_MANAGER_LOGGER, "Plugin '{}' doesn't have a destroy function. Deleting plugin instance with main executable's delete operator, which may cause issues if the plugin was allocated with a different allocator.", plugin_unique_name);
					delete plugin_descriptor.PluginInstance;
				}
				plugin_descriptor.PluginInstance = nullptr;

				ASSERT_N_EQUAL(plugin_descriptor.PluginPlatformHandle, nullptr);
				EmptyResult<std::string> result{ PlatformFreeLibrary(plugin_descriptor.PluginPlatformHandle) };
				if (result.IsError())
				{
					LOG_ERROR_BREAK(PLUGIN_MANAGER_LOGGER, "Plugin '{}''s library file could not be freed : '{}'.", plugin_unique_name, result.ErrorValue());
				}
			}
		}
		LOG_INFO(PLUGIN_MANAGER_LOGGER, "Unloading {} plugin(s).", Plugins.size());
		// Clear plugin map, calling the destructor on each PluginDescriptor object. Because they all have their PluginInstance
		// set to nullptr, the destructor won't be called on the IPlugin field.
		Plugins.clear();
	}

	std::size_t PluginManager::GetRegisteredPluginsCount() const
	{
		return Plugins.size();
	}

	void Plugin::PluginManager::ForEachRegisteredPlugin(PluginVisitor Visitor, void* UserData) const
	{
		ASSERT_N_EQUAL(Visitor, nullptr);

		for (auto& kvp : Plugins)
		{
			Visitor(kvp.second, UserData);
		}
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

}
