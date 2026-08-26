#include <common/Result.h>
#include <plugin/IPlugin.h>
#include <plugin/PluginManager.h>

#include <dlfcn.h> // dlopen, dlsym, dlerror, dlclose, RTLD_LAZY, RTLD_GLOBAL

#include <string> // std::string_literals
#include <format> // std::format

using namespace std::string_literals;

namespace Earendil::Plugin
{
	[[nodiscard]] Result<Plugin::LibraryHandle, std::string> PlatformLoadLibrary(std::string_view PluginPath, [[maybe_unused]] bool SearchDependenciesInCurrentDir)
	{
		void *handle = dlopen(PluginPath.data(), RTLD_LAZY | RTLD_GLOBAL);
		if (handle)
		{
			return Valid(handle);
		}

		return Error(std::format("Could not load plugin : {}.", dlerror()));
	}

	Result<Plugin::LibrarySymbolHandle, std::string> PlatformFindLibrarySymbol(const Plugin::LibraryHandle LibraryHandle, std::string_view SymbolName)
	{
		if (LibraryHandle)
		{
			if (const void *symbol_address = dlsym(static_cast<void*>(LibraryHandle), SymbolName.data()))
			{
				return Valid<Plugin::LibrarySymbolHandle>(symbol_address);
			}
			else
			{
				return Error(std::format("Could not find symbol : {}.", dlerror()));
			}
		}
		else
		{
			return Error("PluginHandle is nullptr."s);
		}
	}

	EmptyResult<std::string> PlatformFreeLibrary(const Plugin::LibraryHandle LibraryHandle)
	{
		if (LibraryHandle)
		{
			// Success return value is 0
			if (dlclose(static_cast<void*>(LibraryHandle)) == 0)
			{
				return EmptyResult<std::string>();
			}
			else
			{
				return Error(std::format("Error freeing library : {}.", dlerror()));
			}
		}
		else
		{
			return Error("PluginHandle is nullptr."s);
		}
	}

	std::string PlatformGetLibraryExtension()
	{
		return ".so";
	}
}