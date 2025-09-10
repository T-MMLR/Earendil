#include <common/Result.h>
#include <plugin/IPlugin.h>
#include <plugin/PluginManager.h>

#include <dlfcn.h> // dlopen, dlsym, dlerror, dlclose, RTLD_LAZY, RTLD_GLOBAL


using namespace std::string_view_literals;

namespace Earendil::Plugin
{
	[[nodiscard]] Result<Plugin::LibraryHandle, std::string_view> PlatformLoadLibrary(std::string_view PluginPath)
	{
		void *handle = dlopen(PluginPath.data(), RTLD_LAZY | RTLD_GLOBAL);
		if (handle)
		{
			return Valid(handle);
		}

		// TODO : log dlerror()
		return Error("Could not load plugin."sv);
	}

	Result<Plugin::LibrarySymbolHandle, std::string_view> PlatformFindLibrarySymbol(const Plugin::LibraryHandle LibraryHandle, std::string_view SymbolName)
	{
		if (LibraryHandle)
		{
			if (const void *symbol_address = dlsym(static_cast<void*>(LibraryHandle), SymbolName.data()))
			{
				return Valid<Plugin::LibrarySymbolHandle>(symbol_address);
			}
			else
			{
				// TODO : log dlerror()
				return Error("Could not find symbol."sv);
			}
		}
		else
		{
			return Error("PluginHandle is nullptr."sv);
		}
	}

	EmptyResult<std::string_view> PlatformFreeLibrary(const Plugin::LibraryHandle LibraryHandle)
	{
		if (LibraryHandle)
		{
			// Success return value is 0
			if (dlclose(static_cast<void*>(LibraryHandle)) == 0)
			{
				return EmptyResult<std::string_view>();
			}
			else
			{
				// TODO : log dlerror()
				return Error("Error freeing library."sv);
			}
		}
		else
		{
			return Error("PluginHandle is nullptr."sv);
		}
	}

	std::string Earendil::Plugin::PlatformGetLibraryExtension()
	{
		return ".so";
	}
}