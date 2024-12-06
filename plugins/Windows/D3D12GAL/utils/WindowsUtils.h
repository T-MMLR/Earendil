#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_WINDOWS_UTILS_H
#define EARENDIL_PLUGINS_D3D12_GAL_WINDOWS_UTILS_H

#include <string> // std::string

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#include <windows.h> // Needed otherwise #error "No Target Architecture"

#include <stringapiset.h> // WCHAR, WideCharToMultiByte

namespace Earendil::Windows
{
	// [[nodiscard]] extern std::string WCharToString(const WCHAR *WStr);
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_WINDOWS_UTILS_H