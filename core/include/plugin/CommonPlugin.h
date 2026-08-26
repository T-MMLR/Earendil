#pragma once

#ifndef EARENDIL_CORE_PLUGIN_COMMON_PLUGIN_H
#define EARENDIL_CORE_PLUGIN_COMMON_PLUGIN_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_VERSION_NUMBER, EARENDIL_PLATFORM_WINDOWS
#include <common/Result.h> // Result

#include <common/CommonMacros.h> // STRINGIFY, CONCAT

#include <stdint.h> // int32_t
#include <string> // std::string
#include <string_view> // std::string_view
#include <type_traits> // std::is_same_v
#include <new> // std::nothrow

namespace Earendil::Plugin
{
	class IPlugin;

	// In the future, this would allow auto discovery of plugins of specific known types
	enum class PluginUsageFlags : int32_t
	{
		// GraphicsService
	};

	/**
	 * @brief Opaque type for a platform-specific handle to a loaded plugin (DLL on windows, DSO on Linux, etc.).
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
	 * @brief Type alias for the factory function DestroyPluginInstance implemented by each plugin.
	 * @see EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY
	*/
	using PluginInstanceDestroyFunction = void(*)(IPlugin*);

	/**
	 * @brief Each platform has to define this free-standing function to implement plugin loading for the specific OS and CPU architecture.
	 * It doesn't initialize the plugin.
	 * On Windows, it would boil down to a call to ::LoadLibraryEx, while on Linux it would be dlopen.
	 * @param PluginPath File path of the plugin, without file extensions.
	 * @return The platform-specific handle of the loaded plugin, or an error message.
	*/
	[[nodiscard]] EARENDIL_API extern Result<Plugin::LibraryHandle, std::string> PlatformLoadLibrary(std::string_view PluginPath, bool SearchDependenciesInCurrentDir = true);
	[[nodiscard]] EARENDIL_API extern Result<Plugin::LibrarySymbolHandle, std::string> PlatformFindLibrarySymbol(const Plugin::LibraryHandle LibraryHandle, std::string_view SymbolName);
	[[nodiscard]] EARENDIL_API extern EmptyResult<std::string> PlatformFreeLibrary(const Plugin::LibraryHandle LibraryHandle);
	/**
	 * @brief 
	 * @return The file extension used for libraries on this platform, with the dot (".dll" on windows, ".so" on Linux, for example).
	 */
	[[nodiscard]] EARENDIL_API extern std::string PlatformGetLibraryExtension();

}

#if defined(EARENDIL_PLATFORM_WINDOWS)
	#if defined(_MSC_VER)
		#define PLUGIN_EXPORT __declspec(dllexport)
	#elif defined(__GNUC__) || defined(__GNUG__)
		// See : https://gcc.gnu.org/onlinedocs/gcc/Microsoft-Windows-Function-Attributes.html
		// This should be equivalent to __declspec(dllexport), both imply visibility "default"
		#define PLUGIN_EXPORT __attribute__((dllexport))
	#else
		#define PLUGIN_EXPORT /* none */
	#endif

	#if defined(_MSC_VER)
		#define PLUGIN_IMPORT __declspec(dllimport)
	#elif defined(__GNUC__) || defined(__GNUG__)
		// See : https://gcc.gnu.org/onlinedocs/gcc/Microsoft-Windows-Function-Attributes.html
		// This should be equivalent to __declspec(dllimport), both imply visibility "default"
		#define PLUGIN_IMPORT __attribute__((dllimport))
	#else
		#define PLUGIN_IMPORT /* none */
	#endif
#else
	#define PLUGIN_EXPORT __attribute__((visibility("default")))
	#define PLUGIN_IMPORT
#endif

#define EARENDIL_PLUGIN_SYMBOL_PREFIX EARENDIL_GENERATED_
#define EARENDIL_PLUGIN_SYMBOL_GET_NAME CONCAT(EARENDIL_PLUGIN_SYMBOL_PREFIX, GetPluginName)
#define EARENDIL_PLUGIN_SYMBOL_GET_VERSION CONCAT(EARENDIL_PLUGIN_SYMBOL_PREFIX, GetPluginVersion)
#define EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY CONCAT(EARENDIL_PLUGIN_SYMBOL_PREFIX, PluginInstanceFactory)
#define EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY CONCAT(EARENDIL_PLUGIN_SYMBOL_PREFIX, PluginInstanceDestroy)

#define EARENDIL_PLUGIN_SYMBOL_GET_NAME_STR STRINGIFY(EARENDIL_PLUGIN_SYMBOL_GET_NAME)
#define EARENDIL_PLUGIN_SYMBOL_GET_VERSION_STR STRINGIFY(EARENDIL_PLUGIN_SYMBOL_GET_VERSION)
#define EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY_STR STRINGIFY(EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY)
#define EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY_STR STRINGIFY(EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY)

#define EARENDIL_PLUGIN(PluginClass) \
	static_assert(std::is_base_of_v<Earendil::Plugin::IPlugin, PluginClass>, #PluginClass" doesn't derive from IPlugin."); \
	extern "C" PLUGIN_EXPORT const char* EARENDIL_PLUGIN_SYMBOL_GET_NAME() \
	{ \
		return #PluginClass; \
	} \
	\
	static_assert(std::is_same_v<decltype(&EARENDIL_PLUGIN_SYMBOL_GET_NAME), Earendil::Plugin::PluginGetNameFunction>, #PluginClass" doesn't implement static " EARENDIL_PLUGIN_SYMBOL_GET_NAME_STR); \
	extern "C" PLUGIN_EXPORT int32_t EARENDIL_PLUGIN_SYMBOL_GET_VERSION() \
	{ \
		return EARENDIL_VERSION_NUMBER; \
	} \
	\
	static_assert(std::is_same_v<decltype(&EARENDIL_PLUGIN_SYMBOL_GET_VERSION), Earendil::Plugin::PluginGetVersionFunction>, #PluginClass" doesn't implement static " EARENDIL_PLUGIN_SYMBOL_GET_VERSION_STR); \
	extern "C" PLUGIN_EXPORT Earendil::Plugin::IPlugin* EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY() \
	{ \
		return new (std::nothrow) PluginClass(); \
	} \
	\
	static_assert(std::is_same_v<decltype(&EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY), Earendil::Plugin::PluginInstanceFactoryFunction>, #PluginClass" doesn't implement static " EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY_STR); \
	extern "C" PLUGIN_EXPORT void EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY(Earendil::Plugin::IPlugin* p) \
	{ \
		delete p; \
	} \
	static_assert(std::is_same_v<decltype(&EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY), Earendil::Plugin::PluginInstanceDestroyFunction>, #PluginClass" doesn't implement static " EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY_STR);



#endif // EARENDIL_CORE_PLUGIN_COMMON_PLUGIN_H