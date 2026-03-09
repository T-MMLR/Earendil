#include <app/IPlatformApplication.h>

#include <app/CommandLine.h> // CommandLine
#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT_EQUAL

using namespace Earendil::App;
using namespace Earendil::Graphics;

IPlatformApplication::IPlatformApplication(const CommandLine& CommandLineArguments) : CommandLineArguments{CommandLineArguments}, PluginManager{}, RegisteredWindows{}
{
}

std::shared_ptr<IPlatformWindow> IPlatformApplication::MakeWindow(const WindowInitialSettings& Desc)
{
	std::shared_ptr<IPlatformWindow> window{ PlatformMakeWindow(Desc, *this) };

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

std::shared_ptr<IPlatformWindow> IPlatformApplication::RegisterExternalWindow(WindowHandle Window)
{
	ASSERT_N_EQUAL(Window, nullptr);

	if (std::shared_ptr<IPlatformWindow> existing_window{ GetWindow(Window) })
	{
		// TODO : log error
		return existing_window;
	}

	std::shared_ptr<IPlatformWindow> external_window{ PlatformMakeExternalWindow(Window, *this) };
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

std::shared_ptr<IPlatformWindow> IPlatformApplication::GetWindow(WindowHandle Window) const
{
	ASSERT_N_EQUAL(Window, nullptr);

	if (auto it{ RegisteredWindows.find(Window) }; it != RegisteredWindows.end())
	{
		return it->second;
	}
	return nullptr;
}

void IPlatformApplication::UnregisterAllWindows()
{
	for (const auto& [key, window] : RegisteredWindows)
	{
		window->Deinitialize();
	}
	RegisteredWindows.clear();
}
