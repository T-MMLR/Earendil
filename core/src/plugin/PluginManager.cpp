#include <common/Result.h>
#include <plugin/PluginManager.h>
#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_ERROR_BREAK, LOG_WARN
#include <common/GeneratedPlatformDefines.h> // EARENDIL_VERSION

#include <string_view> // std::string_view
#include <filesystem> // std::filesystem::directory_iterator
#include <format> // std::format

namespace Earendil
{
	using namespace std::string_view_literals;


	Plugin::PluginManager::~PluginManager()
	{
		UnloadAllPlugins();
	}

	void Plugin::PluginManager::DiscoverAllPlugins()
	{
		std::filesystem::path plugin_search_path{ PLUGINS_DEFAULT_DIRECTORY };
		if (!std::filesystem::is_directory(plugin_search_path))
		{
			LOG_ERROR_BREAK(PLUGIN_MANAGER_LOGGER, "The plugin search path '{}' is not a directory.", plugin_search_path.string());
			return;
		}

		const std::string platform_library_extension{ PlatformGetLibraryExtension() };
		for (const auto& entry : std::filesystem::directory_iterator(plugin_search_path))
		{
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

	EmptyResult<std::string_view> Plugin::PluginManager::RegisterPluginByPath(const std::string& PluginPath)
	{
		// TODO : ensure that plugin isn't already loaded
		const Result<Plugin::LibraryHandle, std::string_view> plugin_result = PlatformLoadLibrary(PluginPath);
		if (plugin_result.IsError())
		{
			// TODO : handle error
			return Earendil::Error("Could not create register plugin."sv);
		}
		else
		{
			Plugin::LibraryHandle loadedPluginHandle = plugin_result.ValidValue();
			ASSERT_N_EQUAL(loadedPluginHandle, nullptr);
			const Result<Plugin::LibrarySymbolHandle, std::string_view> getNameSymbolResult = PlatformFindLibrarySymbol(loadedPluginHandle, EARENDIL_PLUGIN_SYMBOL_GET_NAME_STR);
			if (getNameSymbolResult.IsError())
			{
				// TODO : unload library and return
				return Earendil::Error("Could not find GetName symbol."sv);
			}

			// Call the EARENDIL_PLUGIN_SYMBOL_GET_NAME function and get the plugin's version
			const char* pluginUniqueName = ((PluginGetNameFunction) getNameSymbolResult.ValidValue())();

			const Result<Plugin::LibrarySymbolHandle, std::string_view> getVersionSymbolResult = PlatformFindLibrarySymbol(loadedPluginHandle, EARENDIL_PLUGIN_SYMBOL_GET_VERSION_STR);
			if (getVersionSymbolResult.IsError())
			{
				// TODO : unload library and return
				return Earendil::Error("Could not find GetVersion symbol."sv);
			}

			// Call the EARENDIL_PLUGIN_SYMBOL_GET_VERSION function and get the plugin's version
			const int32_t pluginVersion = ((PluginGetVersionFunction) getVersionSymbolResult.ValidValue())();

			const Result<Plugin::LibrarySymbolHandle, std::string_view> createInstanceSymbolResult = PlatformFindLibrarySymbol(loadedPluginHandle, EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY_STR);
			if (createInstanceSymbolResult.IsError())
			{
				// TODO : unload library and return
				return Earendil::Error("Could not find CreateInstance symbol."sv);
			}

			// Call the EARENDIL_PLUGIN_SYMBOL_CREATE_PLUGIN_INSTANCE function and get the plugin's version
			const PluginInstanceFactoryFunction PluginCreateInstance = (PluginInstanceFactoryFunction) createInstanceSymbolResult.ValidValue();

			auto&& [it, inserted] = Plugins.try_emplace(pluginUniqueName, PluginPath, pluginUniqueName, pluginVersion, loadedPluginHandle, PluginCreateInstance);
			if (!inserted)
			{
				// TODO : log error, plugin already loaded
				return Earendil::Error("Plugin already loaded."sv);
			}

			// TODO : handle return value
			return LoadPlugin(it->second);
		}
	}

	EmptyResult<std::string_view> Plugin::PluginManager::RegisterPluginByName(const std::string &PluginName)
	{
		// TODO : search for plugin in specific directories and call RegisterPluginByPath
		return Earendil::Error("Not implemented."sv);
	}

	Plugin::PluginState Plugin::PluginManager::GetPluginState(const std::string &PluginName) const
	{
		const Plugin::PluginDescriptor * const plugin_descriptor = GetPluginByName(PluginName);
		if (!plugin_descriptor)
		{
			return Plugin::PluginState::NOT_FOUND;
		}

		ASSERT_N_EQUAL(plugin_descriptor->PluginPlatformHandle, nullptr);

		// This corresponds to the plugin instance being created and OnLoad having being called
		if (plugin_descriptor->IsLoaded())
		{
			return Plugin::PluginState::LOADED;
		}
		return Plugin::PluginState::REGISTERED;
	}

	const Plugin::PluginDescriptor* Plugin::PluginManager::GetPluginByName(const std::string &PluginName) const
	{
		const auto& it = Plugins.find(PluginName);
		if (it == Plugins.end())
		{
			return nullptr;
		}

		return &it->second;
	}

	Plugin::PluginDescriptor* Plugin::PluginManager::GetPluginByName(const std::string &PluginName)
	{
		auto&& it = Plugins.find(PluginName);
		if (it == Plugins.end())
		{
			return nullptr;
		}

		return &it->second;
	}

	Earendil::EmptyResult<std::string_view> Plugin::PluginManager::LoadPlugin(const std::string &PluginName)
	{
		Plugin::PluginDescriptor *pluginDescriptor = GetPluginByName(PluginName);
		if (!pluginDescriptor)
		{
			// TODO : maybe try to discover the plugin
			return RegisterPluginByName(PluginName);
		}

		return LoadPlugin(*pluginDescriptor);
	}

	Earendil::EmptyResult<std::string_view> Plugin::PluginManager::LoadPlugin(PluginDescriptor& Descriptor)
	{
		if (Descriptor.PluginInstance)
		{
			return Earendil::Error("Plugin already loaded."sv);
		}

		if (!Descriptor.IsVersionCompatible())
		{
			return Earendil::Error(std::string_view{ std::format("Plugin compiled version {} not compatible with current version {}."sv, Descriptor.GetPluginCompatibilityVersion(), EARENDIL_VERSION) });
		}

		Earendil::Plugin::IPlugin *const plugin_instance{ Descriptor.PluginCreateFunction() };
		if (!plugin_instance)
		{
			return Earendil::Error("Could not create plugin instance using factory function."sv);
		}

		Descriptor.PluginInstance = plugin_instance;
		Descriptor.PluginInstance->OnLoad();
		return Earendil::EmptyResult<std::string_view>{};
	}

	void Plugin::PluginManager::UnloadAllPlugins()
	{
		for (auto &[plugin_unique_name, plugin_descriptor] : Plugins)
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
		// Clear plugin map, calling the destructor on each PluginDescriptor object. Because they all have their PluginInstance
		// set to nullptr, the destructor won't be called on the IPlugin field.
		Plugins.clear();
	}

	bool Plugin::PluginManager::IsCandidatePluginFile(const std::filesystem::path& CandidatePath) const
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
