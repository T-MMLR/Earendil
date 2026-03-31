#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_WINDOW_SERVICE_H
#define EARENDIL_CORE_GRAPHICS_WINDOW_SERVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <service/Service.h>
#include <graphics/IPlatformWindow.h> // IPlatformWindow, WindowInitialSettings, WindowHandle

#include <memory> // std::shared_ptr
#include <unordered_map> // std::unordered_map

namespace Earendil::Graphics
{
	class IWindowService
	{
	public:
		using ContextCompatibilityType = void;

		virtual ~IWindowService();
		[[nodiscard]] inline bool IsContextCompatible() const { return true; };

		[[nodiscard]] EARENDIL_API std::shared_ptr<Earendil::Graphics::IPlatformWindow> CreateAndRegisterWindow(const Earendil::Graphics::WindowInitialSettings& Desc);
		[[nodiscard]] EARENDIL_API std::shared_ptr<Earendil::Graphics::IPlatformWindow> RegisterExternalWindow(Earendil::Graphics::WindowHandle Window);
		[[nodiscard]] EARENDIL_API std::shared_ptr<Earendil::Graphics::IPlatformWindow> GetWindow(Earendil::Graphics::WindowHandle Window) const;
		EARENDIL_API void UnregisterAllWindows();

		[[nodiscard]] static inline constexpr const std::string_view GetServiceUniqueName()
		{
			return "WINDOW_SERVICE";
		}

	protected:
		/**
		 * Protected method, used in MakeWindow.
		 *
		 * Used to create a new IPlatformWindow instance.
		 * Associates the message queue handling of this window to this app.
		 */
		[[nodiscard]] EARENDIL_API virtual std::shared_ptr<Earendil::Graphics::IPlatformWindow> MakeWindow(const Earendil::Graphics::WindowInitialSettings& Desc) = 0;
		/**
		 * Proctected method, used in RegisterExternalWindow.
		 *
		 * Used to create a wrapper IPlatformWindow instance over an already existing OS window.
		 * The message queue handling will be hooked to this app, overriding the window's existing message queu handling procedure.
		 */
		[[nodiscard]] EARENDIL_API virtual std::shared_ptr<Earendil::Graphics::IPlatformWindow> MakeExternalWindow(Earendil::Graphics::WindowHandle Window) = 0;


	public:
		static inline const char* const WINDOW_SERVICE_LOGGER{ "WindowServiceLog" };

	private:
		std::unordered_map<Earendil::Graphics::WindowHandle, std::shared_ptr<Earendil::Graphics::IPlatformWindow>> RegisteredWindows{};
	};

	static_assert(Earendil::Service::ServiceInterface<IWindowService>);
}

#endif EARENDIL_CORE_GRAPHICS_WINDOW_SERVICE_H