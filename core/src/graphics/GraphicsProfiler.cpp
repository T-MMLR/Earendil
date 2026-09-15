#include <graphics/GraphicsProfiler.h>

#include <service/ServiceRegistry.h> // ServiceRegistry
#include <graphics/IGraphicsProfilingService.h> // IGraphicsProfilingService
#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT_CALLED_ONCE

#include <functional> // std::function

using namespace Earendil::Graphics;

bool GraphicsProfiler::Enabled = true;

namespace
{
	static void ExecuteOnAllProfilingServiceImplementations(std::function<void(IGraphicsProfilingService*)> Func)
	{
		Earendil::Service::ServiceRegistry& Registry{ Earendil::Service::ServiceRegistry::GetInstance() };
		for (IGraphicsProfilingService* impl : Registry.GetCompatibleImplementations<IGraphicsProfilingService>())
		{
			ASSERT_N_EQUAL(impl, nullptr);
			// Use std::invoke
			Func(impl);
		}
	}
}

void GraphicsProfiler::Initialize()
{
	ASSERT_CALLED_ONCE();
	ExecuteOnAllProfilingServiceImplementations([](IGraphicsProfilingService* Impl) {
		Impl->Initialize();
	});
}

void GraphicsProfiler::Deinitialize()
{
	ASSERT_CALLED_ONCE();
	ExecuteOnAllProfilingServiceImplementations([](IGraphicsProfilingService* Impl) {
		Impl->Deinitialize();
	});
}

void GraphicsProfiler::BeginCPUEvent(const std::string& EventName)
{
	if (!Enabled)
	{
		return;
	}
	ExecuteOnAllProfilingServiceImplementations([&EventName](IGraphicsProfilingService* Impl) {
		Impl->BeginCPUEvent(EventName);
	});
}

void GraphicsProfiler::EndCPUEvent(const std::string& EventName)
{
	if (!Enabled)
	{
		return;
	}
	ExecuteOnAllProfilingServiceImplementations([&EventName](IGraphicsProfilingService* Impl) {
		Impl->EndCPUEvent(EventName);
	});
}

void GraphicsProfiler::BeginGPUEvent(void *Context, const std::string& EventName)
{
	if (!Enabled)
	{
		return;
	}
	ExecuteOnAllProfilingServiceImplementations([&EventName, Context](IGraphicsProfilingService* Impl) {
		Impl->BeginGPUEvent(Context, EventName);
		});
}

void GraphicsProfiler::EndGPUEvent(void *Context, const std::string& EventName)
{
	if (!Enabled)
	{
		return;
	}
	ExecuteOnAllProfilingServiceImplementations([&EventName, Context](IGraphicsProfilingService* Impl) {
		Impl->EndGPUEvent(Context, EventName);
		});
}

void GraphicsProfiler::SetCPUMarker(const std::string& MarkerName)
{
	if (!Enabled)
	{
		return;
	}
	ExecuteOnAllProfilingServiceImplementations([&MarkerName](IGraphicsProfilingService* Impl) {
		Impl->SetCPUMarker(MarkerName);
	});
}

void GraphicsProfiler::SetGPUMarker(void *Context, const std::string& MarkerName)
{
	if (!Enabled)
	{
		return;
	}
	ExecuteOnAllProfilingServiceImplementations([&MarkerName, Context](IGraphicsProfilingService* Impl) {
		Impl->SetGPUMarker(Context, MarkerName);
		});
}

void GraphicsProfiler::SetStatValue(const std::string& StatName, float Value)
{
	if (!Enabled)
	{
		return;
	}
	ExecuteOnAllProfilingServiceImplementations([&StatName, Value](IGraphicsProfilingService* Impl) {
		Impl->SetStatValue(StatName, Value);
	});
}

void GraphicsProfiler::SetEnabled(bool NewEnabled)
{
	Enabled = NewEnabled;
}

bool Earendil::Graphics::GraphicsProfiler::IsAnyProfilerAvailable()
{
	Earendil::Service::ServiceRegistry& Registry{ Earendil::Service::ServiceRegistry::GetInstance() };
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

ScopedGraphicsGPUEvent::ScopedGraphicsGPUEvent(void *Context, const std::string& ScopedEventName) : EventName{ ScopedEventName }, GPUContext{ Context }
{
	GraphicsProfiler::BeginGPUEvent(GPUContext, EventName);
}

ScopedGraphicsGPUEvent::~ScopedGraphicsGPUEvent()
{
	GraphicsProfiler::EndGPUEvent(GPUContext, EventName);
}
