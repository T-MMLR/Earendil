#include <common/Utils_Windows.h>

EARENDIL_API std::string Earendil::Windows::WCharStrToString(const WCHAR *WStr)
{
	if (WStr)
	{
		// Convert wide char windows string (null-terminated, hence the "-1" input size parameter) to UTF-8 multibyte char string
		// By specifying a 0 size output, the function returns the number of chars needed (including null character)
		int NumCharsIncludingNull = ::WideCharToMultiByte(CP_UTF8, 0, WStr, -1, NULL, 0, NULL, NULL);

		// Create a string from an empty buffer, with NumCharsIncludingNull characters reserved
		std::string str(static_cast<size_t>(NumCharsIncludingNull), 0);

		::WideCharToMultiByte(CP_UTF8, 0, WStr, -1, str.data(), NumCharsIncludingNull, NULL, NULL);

		return str;
	}
	else
	{
		return std::string{};
	}
}
