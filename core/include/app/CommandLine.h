#pragma once

#ifndef EARENDIL_APP_COMMAND_LINE_H
#define EARENDIL_APP_COMMAND_LINE_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <vector> // std::vector
#include <string> // std::string

namespace Earendil::App
{
	class EARENDIL_API CommandLine
	{
	public:
		explicit CommandLine(std::vector<std::string> Arguments);
	private:
		std::vector<std::string> Argugments{};
	};
}

#endif // EARENDIL_APP_COMMAND_LINE_H