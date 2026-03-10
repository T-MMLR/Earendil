#include <graphics/IWindowService.h>

#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT_EQUAL

using namespace Earendil::Graphics;

IWindowService::~IWindowService()
{
	UnregisterAllWindows();
}

std::shared_ptr<IPlatformWindow> IWindowService::CreateWindow(const WindowInitialSettings& Desc)
{
	std::shared_ptr<IPlatformWindow> window{ MakeWindow(Desc) };

	if (!window)
	{
		return nullptr;
	}

	const WindowHandle handle{ window->GetWindowHandle() };
	ASSERT_N_EQUAL(handle, nullptr);

	if (RegisteredWindows.contains(handle))
	{
		// TODO : log error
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
		// TODO : log error
		return existing_window;
	}

	std::shared_ptr<IPlatformWindow> external_window{ MakeExternalWindow(Window) };
	if (!external_window)
	{
		// TODO : log error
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
	for (const auto& [key, window] : RegisteredWindows)
	{
		window->Deinitialize();
	}
	RegisteredWindows.clear();
}
