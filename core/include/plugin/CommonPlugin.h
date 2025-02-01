#pragma once

#ifndef EARENDIL_CORE_PLUGIN_COMMON_PLUGIN_H
#define EARENDIL_CORE_PLUGIN_COMMON_PLUGIN_H

#include <common/CommonDefines.h>
#include <common/Result.h> // Result

#include <stdint.h> // int32_t
#include <string> // std::string
#include <string_view> // std::string_view
#include <type_traits> // std::is_same_v

namespace Earendil::Plugin
{
	class IPlugin;

	enum class PluginUsageFlags : int32_t
	{
		
	};

	/**
	 * @brief Opaque type for a platform-specific handle to a loaded plugin (DLL on windows, DSO on Linux, etc.)
	 */
	using LibraryHandle = void *;
	/**
	 * @brief Opaque type for a platform-specific handle to a plugin symbol.
	 */
	using LibrarySymbolHandle = const void *;
	/**
	 * @brief Type alias for the GetPluginName function implemented by each plugin.
	 * @see EARENDIL_PLUGIN_SYMBOL_GET_NAME
	*/
	using PluginGetNameFunction = const char*(*)();
	/**
	 * @brief Type alias for the GetPluginVersion function implemented by each plugin.
	 * @see EARENDIL_PLUGIN_SYMBOL_GET_VERSION
	*/
	using PluginGetVersionFunction = int32_t(*)();
	/**
	 * @brief Type alias for the factory function CreatePluginInstance implemented by each plugin.
	 * @see EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY
	*/
	using PluginInstanceFactoryFunction = IPlugin*(*)();

	/**
	 * @brief Each platform has to define this free-standing function to implement plugin loading for the specific OS and CPU architecture.
	 * It doesn't initialize the plugin.
	 * On Windows, it would boil down to a call to ::LoadLibraryEx, while on Linux it would be dlopen.
	 * @param PluginPath File path of the plugin, without file extensions.
	 * @return The platform-specific handle of the loaded plugin, or an error message.
	*/
	[[nodiscard]] EARENDIL_API extern Result<Plugin::LibraryHandle, std::string_view> PlatformLoadLibrary(std::string_view PluginPath);
	[[nodiscard]] EARENDIL_API extern Result<Plugin::LibrarySymbolHandle, std::string_view> PlatformFindLibrarySymbol(const Plugin::LibraryHandle LibraryHandle, std::string_view SymbolName);
	[[nodiscard]] EARENDIL_API extern EmptyResult<std::string_view> PlatformFreeLibrary(const Plugin::LibraryHandle LibraryHandle);
	/**
	 * @brief 
	 * @return The file extension used for libraries on this platform, with the dot (".dll" on windows, ".so" on Linux, for example).
	 */
	[[nodiscard]] EARENDIL_API extern std::string PlatformGetLibraryExtension();

}

// TODO : make this multi-platform !
#define DLLEXPORT __declspec(dllexport)
#define DLLIMPORT __declspec(dllimport)

#define STRINGIFY_(S) #S
#define STRINGIFY(S) STRINGIFY_(S)
#define CONCAT_(L, R) L##R
#define CONCAT(L, R) CONCAT_(L, R)

#define EARENDIL_PLUGIN_SYMBOL_PREFIX EARENDIL_GENERATED_
#define EARENDIL_PLUGIN_SYMBOL_GET_NAME CONCAT(EARENDIL_PLUGIN_SYMBOL_PREFIX, GetPluginName)
#define EARENDIL_PLUGIN_SYMBOL_GET_VERSION CONCAT(EARENDIL_PLUGIN_SYMBOL_PREFIX, GetPluginVersion)
#define EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY CONCAT(EARENDIL_PLUGIN_SYMBOL_PREFIX, PluginInstanceFactory)

#define EARENDIL_PLUGIN_SYMBOL_GET_NAME_STR STRINGIFY(EARENDIL_PLUGIN_SYMBOL_GET_NAME)
#define EARENDIL_PLUGIN_SYMBOL_GET_VERSION_STR STRINGIFY(EARENDIL_PLUGIN_SYMBOL_GET_VERSION)
#define EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY_STR STRINGIFY(EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY)

#define EARENDIL_PLUGIN(PluginClass) \
	static_assert(std::is_base_of_v<Earendil::Plugin::IPlugin, PluginClass>, #PluginClass" doesn't derive from IPlugin."); \
	extern "C" DLLEXPORT const char* EARENDIL_PLUGIN_SYMBOL_GET_NAME() \
	{ \
		return #PluginClass; \
	} \
	\
	static_assert(std::is_same_v<decltype(&EARENDIL_PLUGIN_SYMBOL_GET_NAME), Earendil::Plugin::PluginGetNameFunction>); \
	extern "C" DLLEXPORT int32_t EARENDIL_PLUGIN_SYMBOL_GET_VERSION() \
	{ \
		return EARENDIL_VERSION; \
	} \
	\
	static_assert(std::is_same_v<decltype(&EARENDIL_PLUGIN_SYMBOL_GET_VERSION), Earendil::Plugin::PluginGetVersionFunction>); \
	extern "C" DLLEXPORT Earendil::Plugin::IPlugin* EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY() \
	{ \
		return new PluginClass(); \
	} \
	\
	static_assert(std::is_same_v<decltype(&EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY), Earendil::Plugin::PluginInstanceFactoryFunction>); \



#endif // EARENDIL_CORE_PLUGIN_COMMON_PLUGIN_H