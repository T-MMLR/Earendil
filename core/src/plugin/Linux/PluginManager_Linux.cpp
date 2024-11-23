#include <common/Result.h>
#include <plugin/IPlugin.h>
#include <plugin/PluginManager.h>

#include <dlfcn.h> // dlopen, dlsym, dlerror, dlclose, RTLD_LAZY, RTLD_GLOBAL


using namespace std::string_view_literals;

namespace Earendil
{
	[[nodiscard]] Result<Plugin::PluginHandle, std::string_view> PlatformLoadPlugin(std::string_view PluginPath)
	{
		void *handle = dlopen(PluginPath.c_str(), RTLD_LAZY | RTLD_GLOBAL);
		if (handle)
		{
			return Valid(handle);
		}

		// TODO : log dlerror()
		return Error("Could not load plugin."sv);
	}

	Result<Plugin::PluginSymbolHandle, std::string_view> PlatformFindPluginSymbol(const Plugin::PluginHandle PluginHandle, std::string_view SymbolName)
	{
		if (PluginHandle)
		{
			if (const void *symbol_address = dlsym(static_cast<void*>(PluginHandle), SymbolName.c_str()))
			{
				return Valid<Plugin::PluginSymbolHandle>(symbol_address);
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
	EmptyResult<std::string_view> PlatformFreePlugin(const Plugin::PluginHandle PluginHandle)
	{
		if (PluginHandle)
		{
			// Success return value is 0
			if (dlclose(static_cast<void *>(Module)) == 0)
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
}