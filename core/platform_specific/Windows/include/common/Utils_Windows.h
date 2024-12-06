#pragma once

#ifndef EARENDIL_COMMON_UTILS_WINDOWS_H
#define EARENDIL_COMMON_UTILS_WINDOWS_H

#include <common/EarendilExport.h> // EARENDIL_API

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#include <windows.h> // WCHAR

#include <string> // std::string

namespace Earendil::Windows
{
	[[nodiscard]] EARENDIL_API extern std::string WCharStrToString(const WCHAR *WStr);
}

#endif // EARENDIL_COMMON_UTILS_WINDOWS_H