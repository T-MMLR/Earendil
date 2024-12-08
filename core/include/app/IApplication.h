#pragma once

#ifndef EARENDIL_APP_IAPPLICATION_H
#define EARENDIL_APP_IAPPLICATION_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <plugin/PluginManager.h> // PluginManager

namespace Earendil::App
{
	class CommandLine;

	/**
	 * \brief Opaque type for a platform-specific handle to a window.
	 * On windows this is a HWND.
	 */
	using WindowHandle = void *;

	/**
	 * @brief Each platform has to provide a definition for this.
	 */
	class IApplication
	{
	public:
		EARENDIL_API IApplication(const CommandLine& CommandLineArguments);
		EARENDIL_API IApplication(IApplication&&) = default;
		EARENDIL_API IApplication(IApplication&) = delete;

		EARENDIL_API virtual ~IApplication() {};

		EARENDIL_API virtual void Run() = 0;
		EARENDIL_API virtual void RequestTermination(int ExitCode, bool Instant = false) = 0;
		[[nodiscard]] EARENDIL_API virtual WindowHandle GetWindowHandle() const = 0;

		[[nodiscard]] EARENDIL_API virtual Earendil::Plugin::PluginManager &GetPluginManager() { return PluginManager; };
		[[nodiscard]] EARENDIL_API virtual const Earendil::Plugin::PluginManager &GetPluginManager() const { return PluginManager; };
	private:
		const CommandLine& CommandLineArguments;
		Earendil::Plugin::PluginManager PluginManager;
	};
}

#endif // EARENDIL_APP_IAPPLICATION_H