#include <app/ApplicationLoop.h>

#include <app/IPlatformApplication.h> // IPlatformApplication
#include <service/ServiceRegistry.h> // ServiceRegistry
#include <common/Asserts.h> // ASSERT, ASSERT_EQUAL, ASSERT_N_EQUAL
#include<common/Logger.h>

Earendil::App::ApplicationLoop::ApplicationLoop(IPlatformApplication &OwningApplication) : PlatformApp{OwningApplication}, GraphicsService{ nullptr }
{
}

EARENDIL_API void Earendil::App::ApplicationLoop::OnApplicationLoopInitialize()
{
	// This should only be called once
	ASSERT_CALLED_ONCE();

	// TODO : find project

	ASSERT_EQUAL(GraphicsService, nullptr);

	LOG_INFO(EARENDIL_LOGGER, "Application loop initialization.");

	GraphicsService = Earendil::Service::ServiceRegistry::GetInstance().GetOrCreateService<Earendil::Graphics::IGraphicsService>();

	ASSERT_N_EQUAL(GraphicsService, nullptr);

	PlatformApp.GetPluginManager().DiscoverAllPlugins();

	if (Earendil::Service::ServiceRegistry::GetInstance().GetImplementationsCount<Earendil::Graphics::IGraphicsService>() == 0)
	{
		LOG_ERROR_BREAK(EARENDIL_LOGGER, "No IGraphicsService implementation plugin found. Aborting application.");
		PlatformApp.RequestTermination(EXIT_FAILURE);
		return;
	}

	Earendil::Graphics::IGraphicsService *GAL{ Earendil::Service::ServiceRegistry::GetInstance().GetPreferredImplementation<Earendil::Graphics::IGraphicsService>() };

	if (GAL)
	{
		LOG_INFO(EARENDIL_LOGGER, "Chosen graphics API : {}.", GAL->GetAPIName());

		GAL->Setup(true);

		// Print found graphics devices infos
		for (std::size_t i{ 0 }; i < GAL->GetGraphicsDevicesCount(); ++i)
		{
			std::shared_ptr<Earendil::Graphics::IGraphicsDevice> device{ GAL->GetGraphicsDeviceByIndex(i) };
			ASSERT_N_EQUAL(device, nullptr);
			LOG_INFO(EARENDIL_LOGGER, "\tGraphics device [{}] : '{}' (type : {})", i, device->GetDeviceDescription(), fmt::underlying(device->GetDeviceType()));
			const Earendil::Graphics::GraphicsDeviceMemory memory_info{ device->GetCurrentMemoryInfo() };
			LOG_INFO(EARENDIL_LOGGER, "\t\t\tDedicated Device Memory (VRAM) : {}b", memory_info.DedicatedDeviceMemory);
			LOG_INFO(EARENDIL_LOGGER, "\t\t\tReserved System Memory for Device : {}b", memory_info.ReservedSystemMemory);
			LOG_INFO(EARENDIL_LOGGER, "\t\t\tShared (RAM CPU/GPU) Memory : {}b", memory_info.SharedSystemMemory);
			LOG_INFO(EARENDIL_LOGGER, "\t\t\tUMA : {}", memory_info.IsUMA);
			if (memory_info.DeviceLocalMemorySegmentInfo.has_value())
			{
				const Earendil::Graphics::ProcessGraphicsDeviceMemory local_memory{ memory_info.DeviceLocalMemorySegmentInfo.value() };
				LOG_INFO(EARENDIL_LOGGER, "\t\t\tProcess memory : {}/{}b", local_memory.ProcessUsedMemory, local_memory.ProcessMaxMemory);
				LOG_INFO(EARENDIL_LOGGER, "\t\t\tProcess reservation memory : {}/{}b", local_memory.ProcessUsedMemoryForReservation, local_memory.ProcessMaxMemoryForReservation);
			}
			else
			{
				LOG_INFO(EARENDIL_LOGGER, "\t\t\tNo local memory segment.");
			}

			if (memory_info.SystemSharedMemorySegmentInfo.has_value())
			{
				const Earendil::Graphics::ProcessGraphicsDeviceMemory shared_memory{ memory_info.SystemSharedMemorySegmentInfo.value() };
				LOG_INFO(EARENDIL_LOGGER, "\t\t\tProcess memory : {}/{}b", shared_memory.ProcessUsedMemory, shared_memory.ProcessMaxMemory);
				LOG_INFO(EARENDIL_LOGGER, "\t\t\tProcess reservation memory : {}/{}b", shared_memory.ProcessUsedMemoryForReservation, shared_memory.ProcessMaxMemoryForReservation);
			}
			else
			{
				LOG_INFO(EARENDIL_LOGGER, "\t\t\tNo shared memory segment.");
			}
		}

		if (std::shared_ptr<Earendil::Graphics::IGraphicsDevice> software_device{ GAL->GetSoftwareGraphicsDevice() })
		{
			LOG_INFO(EARENDIL_LOGGER, "\tSoftware Graphics device : '{}' (type : {})", software_device->GetDeviceDescription(), fmt::underlying(software_device->GetDeviceType()));
		}

		GAL->Initialize();

		const Earendil::App::WindowHandle window{ GetPlatformApplication().GetWindowHandle() };
		ASSERT_N_EQUAL(window, nullptr);

		Earendil::Graphics::SwapChainCreationSettings Settings
		{
			.BufferSettings = { 1024, 1024, 2, Earendil::Graphics::ResourceFormat::R8G8B8A8, Earendil::Graphics::ValueTypeFlags::UNORM },
			.Windowed = true,
			.Scaling = Earendil::Graphics::SwapChainScalingMode::NO_STRETCH,
			.PresentType = Earendil::Graphics::SwapChainPresentType::SWAP_FLIP_PERSIST_BACK,
			.Alpha = Earendil::Graphics::SwapChainAlphaMode::IGNORE_ALPHA,
			.CreationFlags = static_cast<std::underlying_type_t<Earendil::Graphics::SwapChainCreationFlags>>(Earendil::Graphics::SwapChainCreationFlags::ALLOW_TEARING_IF_SUPPORTED | Earendil::Graphics::SwapChainCreationFlags::ALLOW_CHANGE_FULLSCREEN_STATE),
			.RestrictedOutput = {},
			.Window = window
		};

		std::shared_ptr<Earendil::Graphics::ISwapChain> swap_chain{ GAL->CreateSwapChain(Settings) };
	}
	else
	{
		LOG_ERROR_BREAK(EARENDIL_LOGGER, "No valid IGraphicsService implementation plugin found. Aborting application.");
		PlatformApp.RequestTermination(EXIT_FAILURE);
		return;
	}
}

EARENDIL_API void Earendil::App::ApplicationLoop::OnBeforeRenderFrame()
{
	ASSERT_N_EQUAL(GraphicsService, nullptr);

	Earendil::Graphics::IGraphicsService *GAL{ Earendil::Service::ServiceRegistry::GetInstance().GetPreferredImplementation<Earendil::Graphics::IGraphicsService>() };

	if (GAL)
	{
		GAL->BeforeRenderFrame();
	}
}

EARENDIL_API void Earendil::App::ApplicationLoop::OnApplicationLoopDeinitialize()
{
	ASSERT_N_EQUAL(GraphicsService, nullptr);

	Earendil::Graphics::IGraphicsService *GAL{ Earendil::Service::ServiceRegistry::GetInstance().GetPreferredImplementation<Earendil::Graphics::IGraphicsService>() };

	if (GAL)
	{
		GAL->Deinitialize();
	}
}

Earendil::App::IPlatformApplication& Earendil::App::ApplicationLoop::GetPlatformApplication() const
{
	return PlatformApp;
}
