#pragma once

#ifndef EARENDIL_APP_IAPPLICATION_H
#define EARENDIL_APP_IAPPLICATION_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <plugin/PluginManager.h> // PluginManager
#include <graphics/IPlatformWindow.h> // WindowHandle, IPlatformWindow, WindowDesc

#include <memory> // std::shared_ptr
#include <unordered_map> // std::unordered_map

namespace Earendil::App
{
	class CommandLine;

	/**
	 * @brief Each platform has to provide a definition for this. It defines the low-level parts of the
	 * application, and has the responsibility of creating the ApplicationLoop instance.
	 * This class handles creating the plugin manager, needed for later uses.
	 * It owns a reference to the command line arguments.
	 */
	class IPlatformApplication
	{
	public:
		EARENDIL_API IPlatformApplication(const CommandLine& CommandLineArguments);
		/**
		 * @brief Move constructor is not allowed.
		 */
		EARENDIL_API IPlatformApplication(IPlatformApplication&&) = delete;
		/**
		 * @brief Copy constructor is not allowed.
		 */
		EARENDIL_API IPlatformApplication(IPlatformApplication&) = delete;

		/**
		 * @brief You can override the destructor to provide custom deinitialization code for your
		 * implementation-specific application.
		 */
		EARENDIL_API virtual ~IPlatformApplication() { UnregisterAllWindows(); };

		EARENDIL_API virtual void Run() = 0;
		EARENDIL_API virtual void RequestTermination(int ExitCode, bool Instant = false) = 0;
		[[nodiscard]] EARENDIL_API virtual Earendil::Graphics::WindowHandle GetWindowHandle() const = 0;

		[[nodiscard]] EARENDIL_API virtual Earendil::Plugin::PluginManager& GetPluginManager() { return PluginManager; };
		[[nodiscard]] EARENDIL_API virtual const Earendil::Plugin::PluginManager& GetPluginManager() const { return PluginManager; };

		[[nodiscard]] EARENDIL_API std::shared_ptr<Earendil::Graphics::IPlatformWindow> MakeWindow(const Earendil::Graphics::WindowInitialSettings& Desc);
		[[nodiscard]] EARENDIL_API std::shared_ptr<Earendil::Graphics::IPlatformWindow> RegisterExternalWindow(Earendil::Graphics::WindowHandle Window);
		[[nodiscard]] EARENDIL_API std::shared_ptr<Earendil::Graphics::IPlatformWindow> GetWindow(Earendil::Graphics::WindowHandle Window) const;
		EARENDIL_API void UnregisterAllWindows();
	private:
		const CommandLine& CommandLineArguments;
		Earendil::Plugin::PluginManager PluginManager;
		std::unordered_map<Earendil::Graphics::WindowHandle, std::shared_ptr<Earendil::Graphics::IPlatformWindow>> RegisteredWindows;
	};

	[[nodiscard]] EARENDIL_API extern std::shared_ptr<Earendil::Graphics::IPlatformWindow> PlatformMakeWindow(const Earendil::Graphics::WindowInitialSettings& Desc, IPlatformApplication& OwningApp);
	[[nodiscard]] EARENDIL_API extern std::shared_ptr<Earendil::Graphics::IPlatformWindow> PlatformMakeExternalWindow(Earendil::Graphics::WindowHandle Window, IPlatformApplication& OwningApp);
}

#endif // EARENDIL_APP_IAPPLICATION_H