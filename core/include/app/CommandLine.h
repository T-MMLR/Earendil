#pragma once

#ifndef EARENDIL_APP_COMMAND_LINE_H
#define EARENDIL_APP_COMMAND_LINE_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <vector> // std::vector
#include <string> // std::string
#include <string_view> // std::string_view
#include <cstdint> // std::size_t

namespace Earendil::App
{
	class CommandLine
	{
	public:
		EARENDIL_API explicit CommandLine(std::vector<std::string> Arguments);

		EARENDIL_API std::size_t GetArgumentsCount() const;

		EARENDIL_API std::string_view GetArgumentAt(std::size_t Index) const;
	private:
		std::vector<std::string> Arguments{};
	};
}

#endif // EARENDIL_APP_COMMAND_LINE_H