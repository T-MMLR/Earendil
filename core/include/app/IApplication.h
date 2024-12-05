#pragma once

#ifndef EARENDIL_APP_IAPPLICATION_H
#define EARENDIL_APP_IAPPLICATION_H

#include <common/EarendilExport.h> // EARENDIL_API

namespace Earendil::App
{
	class CommandLine;

	class EARENDIL_API IApplication
	{
	public:
		IApplication(const CommandLine& CommandLineArguments);

		virtual ~IApplication() {};

		virtual void Run() = 0;

	private:
		const CommandLine& CommandLineArguments;
	};
}

#endif // EARENDIL_APP_IAPPLICATION_H