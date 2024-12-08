#include <common/Result.h>
#include <plugin/IPlugin.h>
#include <plugin/PluginManager.h>

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#include <windows.h> // GetLastError
#include <libloaderapi.h> // LoadLibraryEx, FreeLibrary, GetProcAddress

// In this file is the Windows-specific implementation of PluginManager.cpp's extern functions

using namespace std::string_view_literals;

namespace Earendil::Plugin
{
	[[nodiscard]] Result<Plugin::LibraryHandle, std::string_view> PlatformLoadLibrary(std::string_view PluginPath)
	{
		if (const HANDLE Module = ::LoadLibraryEx(PluginPath.data(), NULL, 0))
		{
			return Valid(Module);
		}
		// TODO : log GetLastErrorString
		return Error("Could not load plugin."sv);
	}

	Result<Plugin::LibrarySymbolHandle, std::string_view> PlatformFindLibrarySymbol(const Plugin::LibraryHandle LibraryHandle, std::string_view SymbolName)
	{
		if (LibraryHandle)
		{
			if (const FARPROC ProcAddress = ::GetProcAddress(static_cast<HMODULE>(LibraryHandle), SymbolName.data()))
			{
				return Valid<Plugin::LibrarySymbolHandle>(ProcAddress);
			}
			else
			{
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
			if (::FreeLibrary(static_cast<HMODULE>(LibraryHandle)))
			{
				return EmptyResult<std::string_view>();
			}
			else
			{
				// TODO : log error
				return Error("Error freeing library."sv);
			}
		}
		else
		{
			return Error("PluginHandle is nullptr."sv);
		}
	}

	EARENDIL_API std::string Earendil::Plugin::PlatformGetLibraryExtension()
	{
		return ".dll";
	}
}