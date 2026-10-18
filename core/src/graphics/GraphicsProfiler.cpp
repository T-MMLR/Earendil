#include <graphics/GraphicsProfiler.h>

#include <service/ServiceRegistry.h> // ServiceRegistry
#include <graphics/IGraphicsProfilingService.h> // IGraphicsProfilingService
#include <graphics/commands/ICommandList.h> // ICommandList
#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT_CALLED_ONCE

#include <functional> // std::function, std::invoke

using namespace Earendil::Graphics;
using namespace Earendil::Service;

// Static
bool GraphicsProfiler::Enabled = true;

namespace
{
	static void ExecuteOnAllProfilingServiceImplementations(std::function<void(IGraphicsProfilingService*)> Func)
	{
		Earendil::Service::ServiceRegistry& Registry{ Earendil::Service::ServiceRegistry::GetInstance() };
		for (IGraphicsProfilingService* impl : Registry.GetCompatibleImplementations<IGraphicsProfilingService>())
		{
			ASSERT_N_EQUAL(impl, nullptr);
			std::invoke(Func, impl);
		}
	}
}

void GraphicsProfiler::Initialize()
{
	ASSERT_CALLED_ONCE();
	ServiceRegistry::GetInstance().ExecuteOnCompatibleImplementations<IGraphicsProfilingService>([](IGraphicsProfilingService& Impl) static {
		Impl.Initialize();
	});
}

void GraphicsProfiler::Deinitialize()
{
	ASSERT_CALLED_ONCE();
	ServiceRegistry::GetInstance().ExecuteOnCompatibleImplementations<IGraphicsProfilingService>([](IGraphicsProfilingService& Impl) static {
		Impl.Deinitialize();
	});
}

void GraphicsProfiler::BeginCPUEvent(const std::string& EventName)
{
	if (!Enabled)
	{
		return;
	}
	ServiceRegistry::GetInstance().ExecuteOnCompatibleImplementations<IGraphicsProfilingService>([&EventName](IGraphicsProfilingService& Impl) {
		Impl.BeginCPUEvent(EventName);
	});
}

void GraphicsProfiler::EndCPUEvent(const std::string& EventName)
{
	if (!Enabled)
	{
		return;
	}
	ServiceRegistry::GetInstance().ExecuteOnCompatibleImplementations<IGraphicsProfilingService>([&EventName](IGraphicsProfilingService& Impl) {
		Impl.EndCPUEvent(EventName);
	});
}

void GraphicsProfiler::BeginGPUEvent(ICommandList& CommandList, const std::string& EventName)
{
	if (!Enabled)
	{
		return;
	}
	ServiceRegistry::GetInstance().ExecuteOnCompatibleImplementations<IGraphicsProfilingService>([&CommandList, &EventName](IGraphicsProfilingService& Impl) {
		Impl.BeginGPUEvent(CommandList, EventName);
	});
}

void GraphicsProfiler::EndGPUEvent(ICommandList& CommandList, const std::string& EventName)
{
	if (!Enabled)
	{
		return;
	}
	ServiceRegistry::GetInstance().ExecuteOnCompatibleImplementations<IGraphicsProfilingService>([&CommandList, &EventName](IGraphicsProfilingService& Impl) {
		Impl.EndGPUEvent(CommandList, EventName);
	});
}

void GraphicsProfiler::SetCPUMarker(const std::string& MarkerName)
{
	if (!Enabled)
	{
		return;
	}
	ServiceRegistry::GetInstance().ExecuteOnCompatibleImplementations<IGraphicsProfilingService>([&MarkerName](IGraphicsProfilingService& Impl) {
		Impl.SetCPUMarker(MarkerName);
	});
}

void GraphicsProfiler::SetGPUMarker(ICommandList& CommandList, const std::string& MarkerName)
{
	if (!Enabled)
	{
		return;
	}
	ServiceRegistry::GetInstance().ExecuteOnCompatibleImplementations<IGraphicsProfilingService>([&CommandList, &MarkerName](IGraphicsProfilingService& Impl) {
		Impl.SetGPUMarker(CommandList, MarkerName);
	});
}

void GraphicsProfiler::SetStatValue(const std::string& StatName, float Value)
{
	if (!Enabled)
	{
		return;
	}
	ServiceRegistry::GetInstance().ExecuteOnCompatibleImplementations<IGraphicsProfilingService>([&StatName, Value](IGraphicsProfilingService& Impl) {
		Impl.SetStatValue(StatName, Value);
	});
}

void GraphicsProfiler::SetEnabled(bool NewEnabled)
{
	Enabled = NewEnabled;
}

bool Earendil::Graphics::GraphicsProfiler::IsAnyProfilerAvailable()
{
	Earendil::Service::ServiceRegistry &Registry{ Earendil::Service::ServiceRegistry::GetInstance() };
	return Registry.GetImplementationsCount<IGraphicsProfilingService>() > 0;
}

ScopedGraphicsCPUEvent::ScopedGraphicsCPUEvent(const std::string& ScopedEventName) : EventName{ ScopedEventName }
{
	GraphicsProfiler::BeginCPUEvent(EventName);
}

ScopedGraphicsCPUEvent::~ScopedGraphicsCPUEvent()
{
	GraphicsProfiler::EndCPUEvent(EventName);
}

ScopedGraphicsGPUEvent::ScopedGraphicsGPUEvent(ICommandList& CommandList, const std::string& ScopedEventName) : EventName{ ScopedEventName }, CommandListContext{ &CommandList }
{
	// CommandList.BeginGPUEvent(ScopedEventName);
}

ScopedGraphicsGPUEvent::~ScopedGraphicsGPUEvent()
{
	ASSERT_N_EQUAL(CommandListContext, nullptr);
	// CommandListContext->EndGPUEvent(EventName);
}
