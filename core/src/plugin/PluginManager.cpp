#include <common/Result.h>
#include <plugin/PluginManager.h>
#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT
#include <common/Logger.h> // LOG_ERROR_BREAK, LOG_WARN, LOG_INFO
#include <common/GeneratedPlatformDefines.h> // EARENDIL_VERSION

#include <string_view> // std::string_view
#include <filesystem> // std::filesystem::directory_iterator
#include <format> // std::format

namespace Earendil
{
	using namespace std::string_view_literals;
	using namespace Plugin;


	PluginManager::~PluginManager()
	{
		UnloadAllPlugins();
	}

	void PluginManager::DiscoverAllPlugins()
	{
		if (!Plugins.empty())
		{
			LOG_WARN(PLUGIN_MANAGER_LOGGER, "Called DiscoverAllPlugins when some plugins are already loaded. Calling UnloadAllPlugins first.");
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

		const std::string platform_library_extension{ PlatformGetLibraryExtension() };

		// Iterate recursively on any file/directory within the plugins directory
		for (const auto& entry : std::filesystem::recursive_directory_iterator(plugin_search_path))
		{
			// Skip directories
			if (!std::filesystem::is_regular_file(entry.path()))
			{
				continue;
			}

			if (IsCandidatePluginFile(entry.path()))
			{
				EmptyResult<std::string_view> result{ RegisterPluginByPath(entry.path().string()) };
				if (result.IsError())
				{
					LOG_WARN(PLUGIN_MANAGER_LOGGER, "Candidate file at path '{}' could not be registered as a plugin : '{}'.", entry.path().string(), result.ErrorValue());
				}
			}
#if defined(EARENDIL_DEBUG)
			else
			{
				LOG_WARN(PLUGIN_MANAGER_LOGGER, "Found non plugin file in plugin search path : '{}'.", entry.path().string());
			}
#endif
		}
		// TODO : implement and handle plugins that need auto-register and those that need to be loaded manually, use PluginSearchPaths
	}

	EmptyResult<std::string_view> PluginManager::RegisterPluginByPath(const std::string& PluginPath)
	{
		// TODO : ensure that plugin isn't already loaded
		const Result<LibraryHandle, std::string_view> plugin_result = PlatformLoadLibrary(PluginPath);
		if (plugin_result.IsError())
		{
			// TODO : handle error
			return Error("Could not create register plugin."sv);
		}
		else
		{
			LibraryHandle plugin_handle = plugin_result.ValidValue();
			ASSERT_N_EQUAL(plugin_handle, nullptr);
			const Result<LibrarySymbolHandle, std::string_view> get_name_symbol_result = PlatformFindLibrarySymbol(plugin_handle, EARENDIL_PLUGIN_SYMBOL_GET_NAME_STR);
			if (get_name_symbol_result.IsError())
			{
				// TODO : unload library and return
				return Error("Could not find GetName symbol."sv);
			}

			// Call the EARENDIL_PLUGIN_SYMBOL_GET_NAME function and get the plugin's version
			const char* plugin_unique_name = ((PluginGetNameFunction) get_name_symbol_result.ValidValue())();

			const Result<LibrarySymbolHandle, std::string_view> get_version_symbol_result{ PlatformFindLibrarySymbol(plugin_handle, EARENDIL_PLUGIN_SYMBOL_GET_VERSION_STR) };
			if (get_version_symbol_result.IsError())
			{
				// TODO : unload library and return
				return Error("Could not find GetVersion symbol."sv);
			}

			// Call the EARENDIL_PLUGIN_SYMBOL_GET_VERSION function and get the plugin's version
			const int32_t plugin_version = ((PluginGetVersionFunction) get_version_symbol_result.ValidValue())();

			const Result<LibrarySymbolHandle, std::string_view> create_instance_symbol_result = PlatformFindLibrarySymbol(plugin_handle, EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY_STR);
			if (create_instance_symbol_result.IsError())
			{
				// TODO : unload library and return
				return Error("Could not find CreateInstance symbol."sv);
			}

			// Call the EARENDIL_PLUGIN_SYMBOL_CREATE_PLUGIN_INSTANCE function and get the plugin's version
			const PluginInstanceFactoryFunction plugin_create_instance_fn{ (PluginInstanceFactoryFunction)create_instance_symbol_result.ValidValue() };

			auto&& [it, inserted] = Plugins.try_emplace(plugin_unique_name, PluginPath, plugin_unique_name, plugin_version, plugin_handle, plugin_create_instance_fn);
			if (!inserted)
			{
				// TODO : log error, plugin already loaded
				return Error("Plugin already loaded."sv);
			}

			// TODO : handle return value
			return LoadPlugin(it->second);
		}
	}

	EmptyResult<std::string_view> PluginManager::RegisterPluginByName(const std::string &PluginName)
	{
		// TODO : search for plugin in specific directories and call RegisterPluginByPath
		return Error("Not implemented."sv);
	}

	PluginState PluginManager::GetPluginState(const std::string &PluginName) const
	{
		const PluginDescriptor* const plugin_descriptor{ GetPluginByName(PluginName) };
		if (!plugin_descriptor)
		{
			return PluginState::NOT_FOUND;
		}

		ASSERT_N_EQUAL(plugin_descriptor->PluginPlatformHandle, nullptr);

		// This corresponds to the plugin instance being created and OnLoad having being called
		if (plugin_descriptor->IsLoaded())
		{
			return PluginState::LOADED;
		}
		return PluginState::REGISTERED;
	}

	const PluginDescriptor* PluginManager::GetPluginByName(const std::string& PluginName) const
	{
		const auto& it = Plugins.find(PluginName);
		if (it == Plugins.end())
		{
			return nullptr;
		}

		return &it->second;
	}

	PluginDescriptor* PluginManager::GetPluginByName(const std::string& PluginName)
	{
		auto&& it = Plugins.find(PluginName);
		if (it == Plugins.end())
		{
			return nullptr;
		}

		return &it->second;
	}

	EmptyResult<std::string_view> PluginManager::LoadPlugin(const std::string& PluginName)
	{
		PluginDescriptor* plugin_descriptor{ GetPluginByName(PluginName) };
		if (!plugin_descriptor)
		{
			// TODO : maybe try to discover the plugin
			return RegisterPluginByName(PluginName);
		}

		return LoadPlugin(*plugin_descriptor);
	}

	EmptyResult<std::string_view> PluginManager::LoadPlugin(PluginDescriptor& Descriptor)
	{
		if (Descriptor.PluginInstance)
		{
			return Error("Plugin already loaded."sv);
		}

		if (!Descriptor.IsVersionCompatible())
		{
			return Error(std::string_view{ std::format("Plugin compiled version {} not compatible with current version {}."sv, Descriptor.GetPluginCompatibilityVersion(), EARENDIL_VERSION) });
		}

		IPlugin *const plugin_instance{ Descriptor.PluginCreateFunction() };
		if (!plugin_instance)
		{
			return Error("Could not create plugin instance using factory function."sv);
		}

		Descriptor.PluginInstance = plugin_instance;
		Descriptor.PluginInstance->OnLoad();
		return EmptyResult<std::string_view>{};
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
				delete plugin_descriptor.PluginInstance;
				plugin_descriptor.PluginInstance = nullptr;

				ASSERT_N_EQUAL(plugin_descriptor.PluginPlatformHandle, nullptr);
				EmptyResult<std::string_view> result{ PlatformFreeLibrary(plugin_descriptor.PluginPlatformHandle) };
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

	bool PluginManager::IsCandidatePluginFile(const std::filesystem::path& CandidatePath) const
	{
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

}
