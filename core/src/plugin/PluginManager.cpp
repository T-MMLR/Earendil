#include <common/Result.h>
#include <plugin/PluginManager.h>

#include <string_view> // std::string_view

namespace Earendil
{
	using namespace std::string_view_literals;

	/**
	 * @brief Each platform has to define this function to implement plugin loading for the specific OS and CPU architecture.
	 * It doesn't initialize the plugin.
	 * On Windows, it would boil down to a call to ::LoadLibraryEx, while on Linux it would be dlopen.
	 * @param PluginPath File path of the plugin, without file extensions.
	 * @return The platform-specific handle of the loaded plugin, or an error message.
	*/
	[[nodiscard]] extern Result<Plugin::PluginHandle, std::string_view> PlatformLoadPlugin(std::string_view PluginPath);
	[[nodiscard]] extern Result<Plugin::PluginSymbolHandle, std::string_view> PlatformFindPluginSymbol(const Plugin::PluginHandle PluginHandle, std::string_view SymbolName);
	[[nodiscard]] extern EmptyResult<std::string_view> PlatformFreePlugin(const Plugin::PluginHandle PluginHandle);


	Plugin::PluginManager::~PluginManager()
	{
		UnloadAllPlugins();
	}

	void Plugin::PluginManager::DiscoverAllPlugins()
	{
		// TODO : implement and handle plugins that need auto-register and those that need to be loaded manually, use PluginSearchPaths
	}

	EmptyResult<std::string_view> Plugin::PluginManager::RegisterPluginByPath(const std::string& PluginPath)
	{
		// TODO : ensure that plugin isn't already loaded
		const Result<Plugin::PluginHandle, std::string_view> pluginResult = PlatformLoadPlugin(PluginPath);
		if (pluginResult.IsError())
		{
			// TODO : handle error
			return Earendil::Error("Could not create register plugin."sv);
		}
		else
		{
			Plugin::PluginHandle loadedPluginHandle = pluginResult.ValidValue();
			// TODO : add assert(loadedPluginHandle != nullptr)
			const Result<Plugin::PluginSymbolHandle, std::string_view> getNameSymbolResult = PlatformFindPluginSymbol(loadedPluginHandle, EARENDIL_PLUGIN_SYMBOL_GET_NAME_STR);
			if (getNameSymbolResult.IsError())
			{
				// TODO : unload library and return
				return Earendil::Error("Could not find GetName symbol."sv);
			}

			// Call the EARENDIL_PLUGIN_SYMBOL_GET_VERSION function and get the plugin's version
			const char* pluginUniqueName = ((PluginGetNameFunction) getNameSymbolResult.ValidValue())();

			const Result<Plugin::PluginSymbolHandle, std::string_view> getVersionSymbolResult = PlatformFindPluginSymbol(loadedPluginHandle, EARENDIL_PLUGIN_SYMBOL_GET_VERSION_STR);
			if (getVersionSymbolResult.IsError())
			{
				// TODO : unload library and return
				return Earendil::Error("Could not find GetVersion symbol."sv);
			}

			// Call the EARENDIL_PLUGIN_SYMBOL_GET_VERSION function and get the plugin's version
			const int32_t pluginVersion = ((PluginGetVersionFunction) getVersionSymbolResult.ValidValue())();

			const Result<Plugin::PluginSymbolHandle, std::string_view> createInstanceSymbolResult = PlatformFindPluginSymbol(loadedPluginHandle, EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY_STR);
			if (createInstanceSymbolResult.IsError())
			{
				// TODO : unload library and return
				return Earendil::Error("Could not find CreateInstance symbol."sv);
			}

			// Call the EARENDIL_PLUGIN_SYMBOL_CREATE_PLUGIN_INSTANCE function and get the plugin's version
			const PluginInstanceFactoryFunction PluginCreateInstance = (PluginInstanceFactoryFunction) createInstanceSymbolResult.ValidValue();

			auto [it, inserted] = Plugins.try_emplace(pluginUniqueName, PluginPath, pluginUniqueName, pluginVersion, loadedPluginHandle, PluginCreateInstance);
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
		return Earendil::Error("Could not find GetName symbol."sv);
	}

	Plugin::PluginState Plugin::PluginManager::GetPluginState(const std::string &PluginName) const
	{
		const Plugin::PluginDescriptor * const pluginDescriptor = GetPluginByName(PluginName);
		if (!pluginDescriptor)
		{
			return Plugin::PluginState::NOT_FOUND;
		}

		// TODO : assert(pluginDescriptor->PluginPlatformHandle != nullptr)
		if (pluginDescriptor->PluginInstance)
		{
			return Plugin::PluginState::LOADED;
		}
		return Plugin::PluginState::REGISTERED;
	}

	const Plugin::PluginDescriptor* Plugin::PluginManager::GetPluginByName(const std::string &PluginName) const
	{
		auto it = Plugins.find(PluginName);
		if (it == Plugins.end())
		{
			return nullptr;
		}

		return &it->second;
	}

	Plugin::PluginDescriptor* Plugin::PluginManager::GetPluginByName(const std::string &PluginName)
	{
		auto it = Plugins.find(PluginName);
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
			return Earendil::Error("Plugin not found."sv);
		}

		return LoadPlugin(*pluginDescriptor);
	}

	Earendil::EmptyResult<std::string_view> Plugin::PluginManager::LoadPlugin(PluginDescriptor &PluginDescriptor)
	{
		if (PluginDescriptor.PluginInstance)
		{
			return Earendil::Error("Plugin already loaded."sv);
		}

		Earendil::Plugin::IPlugin *pluginInstance = PluginDescriptor.PluginCreateFunction();
		if (!pluginInstance)
		{
			return Earendil::Error("Could not create plugin instance using factory function."sv);
		}

		PluginDescriptor.PluginInstance = std::unique_ptr<IPlugin>{ pluginInstance };
		PluginDescriptor.PluginInstance->OnLoad();
		return Earendil::EmptyResult<std::string_view>{};
	}

	void Plugin::PluginManager::UnloadAllPlugins()
	{
		for (auto &[PluginUniqueName, PluginDescriptor] : Plugins)
		{
			if (PluginDescriptor.PluginInstance)
			{
				PluginDescriptor.PluginInstance->OnUnload();
				// Manually set the unique_ptr to nullptr so that the allocated memory is freed.
				// After PlatformFreePlugin has been called, the plugin's library has been unloaded from the memory space,
				// which means that when calling Plugins.clear(), we need to make sure that IPlugin's overloaded destructor won't
				// be called afterwards.
				PluginDescriptor.PluginInstance = nullptr;
				// TODO : assert(PluginDescriptor.PluginPlatformHandle != nullptr)
				std::ignore = PlatformFreePlugin(PluginDescriptor.PluginPlatformHandle);
				// TODO : handle result
			}
		}
		// Clear plugin map, calling the destructor on each PluginDescriptor object. Because they all have their PluginInstance
		// set to nullptr, the destructor won't be called on the IPlugin field.
		Plugins.clear();
	}

}
