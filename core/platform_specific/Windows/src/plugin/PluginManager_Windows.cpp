#include <common/Result.h>
#include <plugin/IPlugin.h>
#include <plugin/PluginManager.h>
#include <common/Utils_Windows.h> // GetLastErrorCodeString

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif // NOMINMAX

#include <windows.h> // GetLastError
#include <libloaderapi.h> // LoadLibraryEx, FreeLibrary, GetProcAddress

#include <string> // std::string_literals
#include <format> // std::format

// In this file is the Windows-specific implementation of PluginManager.cpp's extern functions

using namespace std::string_literals;

namespace Earendil::Plugin
{
	[[nodiscard]] Result<Plugin::LibraryHandle, std::string> PlatformLoadLibrary(std::string_view PluginPath, bool SearchDependenciesInCurrentDir)
	{
		// See : https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-search-order
		// See : https://www.akshayjain.blog/post/understanding-the-windows-dll-search-order-a-deep-dive-into-internals-and-security-implications

		// LOAD_LIBRARY_SEARCH_DEFAULT_DIRS = search in main exe directory AND search in system32 AND search in user provided directories (with AddDllDirectory, SetDllDirectory or SetDefaultDllDirectories)
		// LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR = search in current DLL directory
		// All these specify how DLLs referenced by this DLLs should be searched. This avoids the need to copy plugin dependencies next to the executable.
		// 0 = default behavior, of LoadLibrary
		if (const ::HANDLE module{ ::LoadLibraryEx(PluginPath.data(), NULL, SearchDependenciesInCurrentDir ? (LOAD_LIBRARY_SEARCH_SYSTEM32 | LOAD_LIBRARY_SEARCH_USER_DIRS | LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR) : 0 )})
		{
			return Valid(module);
		}
		return Error(std::format("Could not load plugin : {}.", Earendil::Windows::GetLastErrorCodeString()));
	}

	Result<Plugin::LibrarySymbolHandle, std::string> PlatformFindLibrarySymbol(const Plugin::LibraryHandle LibraryHandle, std::string_view SymbolName)
	{
		if (LibraryHandle)
		{
			if (const ::FARPROC proc_address{ ::GetProcAddress(static_cast<HMODULE>(LibraryHandle), SymbolName.data()) })
			{
				return Valid<Plugin::LibrarySymbolHandle>(reinterpret_cast<Plugin::LibrarySymbolHandle>(proc_address));
			}
			else
			{
				return Error("Could not find symbol."s);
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
			if (::FreeLibrary(static_cast<HMODULE>(LibraryHandle)))
			{
				return EmptyResult<std::string>();
			}
			else
			{
				return Error(std::format("Error freeing library : {}.", Earendil::Windows::GetLastErrorCodeString()));
			}
		}
		else
		{
			return Error("PluginHandle is nullptr."s);
		}
	}

	std::string PlatformGetLibraryExtension()
	{
		return ".dll";
	}
}