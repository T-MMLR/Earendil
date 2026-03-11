#include <graphics/IWindowService.h>

#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT_EQUAL
#include <common/Logger.h> // LOG_ERROR_BREAK, LOG_INFO

using namespace Earendil::Graphics;

IWindowService::~IWindowService()
{
	UnregisterAllWindows();
}

std::shared_ptr<IPlatformWindow> IWindowService::CreateAndRegisterWindow(const WindowInitialSettings& Desc)
{
	LOG_INFO(WINDOW_SERVICE_LOGGER, "Creating new window (windowed size : {} x {}) with title '{}' in screen mode {}.", Desc.Width, Desc.Height, Desc.Title.value_or("<none>"), fmt::underlying(Desc.InitialScreenMode));
	std::shared_ptr<IPlatformWindow> window{ MakeWindow(Desc) };

	if (!window)
	{
		return nullptr;
	}

	const WindowHandle handle{ window->GetWindowHandle() };
	ASSERT_N_EQUAL(handle, nullptr);

	if (RegisteredWindows.contains(handle))
	{
		LOG_ERROR_BREAK(WINDOW_SERVICE_LOGGER, "Tried to create new window, returned handle was '{}' which is already registered.", handle);
		return nullptr;
	}

	RegisteredWindows[handle] = window;

	return window;
}

std::shared_ptr<IPlatformWindow> IWindowService::RegisterExternalWindow(WindowHandle Window)
{
	ASSERT_N_EQUAL(Window, nullptr);

	if (std::shared_ptr<IPlatformWindow> existing_window{ GetWindow(Window) })
	{
		LOG_ERROR_BREAK(WINDOW_SERVICE_LOGGER, "Tried to register external window, with handle '{}' which is already registered.", Window);
		return existing_window;
	}

	std::shared_ptr<IPlatformWindow> external_window{ MakeExternalWindow(Window) };
	if (!external_window)
	{
		LOG_ERROR_BREAK(WINDOW_SERVICE_LOGGER, "Tried to register external window, couldn't create IPlatformWindow instance for handle '{}'.", Window);
		return nullptr;
	}

	const WindowHandle handle{ external_window->GetWindowHandle() };
	ASSERT_EQUAL(handle, Window);

	RegisteredWindows[handle] = external_window;

	return external_window;
}

std::shared_ptr<IPlatformWindow> IWindowService::GetWindow(WindowHandle Window) const
{
	ASSERT_N_EQUAL(Window, nullptr);

	if (auto it{ RegisteredWindows.find(Window) }; it != RegisteredWindows.end())
	{
		return it->second;
	}
	return nullptr;
}

void IWindowService::UnregisterAllWindows()
{
	LOG_INFO(WINDOW_SERVICE_LOGGER, "Unregistering all windows (count : {}).", RegisteredWindows.size());
	for (const auto& [key, window] : RegisteredWindows)
	{
		if (window && window->IsValid())
		{
			window->Close();
		}
	}
	RegisteredWindows.clear();
}
