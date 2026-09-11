#pragma once

#ifndef EARENDIL_CORE_PLUGIN_COMMON_PLUGIN_H
#define EARENDIL_CORE_PLUGIN_COMMON_PLUGIN_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_VERSION_NUMBER, EARENDIL_PLATFORM_WINDOWS
#include <common/Result.h> // Result

#include <common/CommonMacros.h> // STRINGIFY, CONCAT
#include <common/Version.h> // EarendilVersion, EARENDIL_VERSION

#include <cstddef> // std::size_t
#include <stdint.h> // std::int32_t
#include <string> // std::string
#include <string_view> // std::string_view
#include <type_traits> // std::is_same_v
#include <new> // std::nothrow
#include <initializer_list> // std::initializer_list

namespace Earendil::Plugin
{
	class IPlugin;

	// In the future, this would allow auto discovery of plugins of specific known types
	enum class PluginUsageFlags : std::int32_t
	{
		// GraphicsService
	};

	

	struct PluginDependency
	{
	public:
		const char *DependencyName;
		enum class PluginRequirementType {
			MANDATORY,
			OPTIONAL
		} Requirement{ PluginRequirementType::MANDATORY };

	public:
		// We can't make it "explicit" as string literals are const char[N], which requires an implicit conversion to const char*
		inline PluginDependency(const char *DependencyName, PluginRequirementType Mandatory=PluginRequirementType::MANDATORY) noexcept : DependencyName{ DependencyName }, Requirement{ PluginRequirementType::MANDATORY }
		{
		}
	};

	struct PluginManifest
	{
	public:
		const char *PluginName;
		Earendil::EarendilVersion PluginCompatibleVersion{ Earendil::EARENDIL_VERSION };
		bool InitializeOnRegister;
		const char *AuthorName;
		const char *Description;
		PluginDependency *Dependencies;
		std::size_t DependenciesCount;
	};

	/**
	 * @brief Opaque type for a platform-specific handle to a loaded plugin (DLL on windows, DSO on Linux, etc.).
	 */
	using LibraryHandle = void*;
	/**
	 * @brief Opaque type for a platform-specific handle to a plugin symbol.
	 */
	using LibrarySymbolHandle = const void*;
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
// This is a mandatory symbol
#define EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY CONCAT(EARENDIL_PLUGIN_SYMBOL_PREFIX, PluginInstanceFactory)
// This is a mandatory symbol
#define EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY CONCAT(EARENDIL_PLUGIN_SYMBOL_PREFIX, PluginInstanceDestroy)
#define EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_VARIABLE CONCAT(EARENDIL_PLUGIN_SYMBOL_PREFIX, PluginManifestVariable)
#define EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_DEPENDENCIES_VARIABLE CONCAT(EARENDIL_PLUGIN_SYMBOL_PREFIX, PluginDependenciesNames)

#define EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY_STR STRINGIFY(EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY)
#define EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY_STR STRINGIFY(EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY)
#define EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_VARIABLE_STR STRINGIFY(EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_VARIABLE)

#define EARENDIL_PLUGIN_IMPLEMENTATION(PluginClass) \
	extern "C" PLUGIN_EXPORT Earendil::Plugin::PluginManifest EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_VARIABLE{ \
		.PluginName=#PluginClass, \
		.PluginCompatibleVersion=Earendil::EARENDIL_VERSION, \
		.InitializeOnRegister=true, \
		.AuthorName="Unknown Author", \
		.Description=#PluginClass" plugin", \
		.Dependencies=nullptr, \
		.DependenciesCount=0 \
	}; \
	\
	static_assert(std::is_same_v<decltype(EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_VARIABLE), Earendil::Plugin::PluginManifest>); \
	\
	extern "C" PLUGIN_EXPORT Earendil::Plugin::IPlugin* EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY() \
	{ \
		Earendil::Plugin::IPlugin* plugin{ new (std::nothrow) PluginClass() }; \
		plugin->EARENDIL_GENERATED_InitializePluginManifest(&EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_VARIABLE); \
		return plugin; \
	} \
	\
	static_assert(std::is_same_v<decltype(&EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY), Earendil::Plugin::PluginInstanceFactoryFunction>, #PluginClass" doesn't implement static " EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY_STR); \
	\
	extern "C" PLUGIN_EXPORT void EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY(Earendil::Plugin::IPlugin* p) \
	{ \
		delete p; \
	} \
	\
	static_assert(std::is_same_v<decltype(&EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY), Earendil::Plugin::PluginInstanceDestroyFunction>, #PluginClass" doesn't implement static " EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY_STR);

template <typename T, std::size_t N>
consteval std::size_t ConstevalArraySize(T(&)[N]) {
	return N;
}

#define EARENDIL_PLUGIN_IMPLEMENTATION_WITH_MANIFEST(PluginClass, DependenciesWithParentheses, ...) \
	/* We have to use this trick because there can not be zero-sized arrays */ \
	static Earendil::Plugin::PluginDependency EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_DEPENDENCIES_VARIABLE[] = { "<begin>", DependenciesWithParentheses }; \
	extern "C" PLUGIN_EXPORT Earendil::Plugin::PluginManifest EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_VARIABLE{ \
	\
		.PluginName=#PluginClass, \
		.PluginCompatibleVersion=Earendil::EARENDIL_VERSION, \
		__VA_ARGS__, \
		.Dependencies=EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_DEPENDENCIES_VARIABLE + 1, \
		.DependenciesCount=(ConstevalArraySize(EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_DEPENDENCIES_VARIABLE) - 1) \
	}; \
	\
	static_assert(std::is_same_v<decltype(EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_VARIABLE), Earendil::Plugin::PluginManifest>); \
	\
	extern "C" PLUGIN_EXPORT Earendil::Plugin::IPlugin* EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY() \
	{ \
		Earendil::Plugin::IPlugin *plugin{ new (std::nothrow) PluginClass() }; \
		plugin->EARENDIL_GENERATED_InitializePluginManifest(&EARENDIL_PLUGIN_SYMBOL_PLUGIN_MANIFEST_VARIABLE); \
		return plugin; \
	} \
	\
	static_assert(std::is_same_v<decltype(&EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY), Earendil::Plugin::PluginInstanceFactoryFunction>, #PluginClass" doesn't implement static " EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_FACTORY_STR); \
	\
	extern "C" PLUGIN_EXPORT void EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY(Earendil::Plugin::IPlugin* p) \
	{ \
		delete p; \
	} \
	\
	static_assert(std::is_same_v<decltype(&EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY), Earendil::Plugin::PluginInstanceDestroyFunction>, #PluginClass" doesn't implement static " EARENDIL_PLUGIN_SYMBOL_PLUGIN_INSTANCE_DESTROY_STR);

#endif // EARENDIL_CORE_PLUGIN_COMMON_PLUGIN_H