#include <app/ApplicationLoop.h>

#include <app/IPlatformApplication.h> // IPlatformApplication
#include <app/PlatformInfo.h> // KnownPlatform, PlatformGetKnownPlatform, PlatformGetOSDescription
#include <service/ServiceRegistry.h> // ServiceRegistry
#include <common/Asserts.h> // ASSERT, ASSERT_EQUAL, ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_INFO, LOG_ERROR_BREAK
#include <graphics/GraphicsProfiler.h> // GraphicsProfiler, ScopedGraphicsGPUEvent
#include <graphics/IDisplayManagementService.h>
#include <graphics/DisplayMode.h> // IsHDRStandardHDR, HDRStandard
#include <graphics/IGraphicsLogicalDevice.h> // IGraphicsLogicalDevice
#include <graphics/resources/ResourceManager.h> // ResourceManager
#include <graphics/resources/types/Buffer.h> // BufferCreationDesc
#include <graphics/IWindowService.h> // IWindowService
#include <graphics/commands/private/CommandRecorder.h>
#include <graphics/commands/core/CommandProfilingEventMarker.h>

using namespace Earendil::App;
using namespace Earendil::Service;
using namespace Earendil::Graphics;

static std::size_t tick{ 0 };

ApplicationLoop::ApplicationLoop(IPlatformApplication& OwningApplication) : PlatformApp{OwningApplication}
{
}

void ApplicationLoop::OnApplicationLoopInitialize()
{
	// This should only be called once
	ASSERT_CALLED_ONCE();

	// TODO : find project

	LOG_INFO(EARENDIL_LOGGER, "Application loop initialization.");

	tick = 0;

	if (std::optional<KnownPlatform> platform{ PlatformGetKnownPlatform() })
	{
		LOG_INFO(EARENDIL_LOGGER, "Known platform : {}.", fmt::underlying(platform.value()));
	}
	else
	{
		LOG_INFO(EARENDIL_LOGGER, "Unknown platform.");
	}

	LOG_INFO(EARENDIL_LOGGER, "OS description : {}.", PlatformGetOSDescription());
	

	CallbackToken token{ PlatformApp.GetPluginManager().GetPluginsDiscoveredEvent().AddCallback([]() -> void
	{
		LOG_INFO(EARENDIL_LOGGER, "Finished discovering all plugins.");
	}) };
	PlatformApp.GetPluginManager().Initialize();

	PlatformApp.GetPluginManager().ForEachRegisteredPlugin([](const Earendil::Plugin::PluginDescriptor& Plugin, void*) {
		LOG_INFO(EARENDIL_LOGGER, "Registered plugin '{}' : Path ({}), Loaded {}, Version {}.", Plugin.GetPluginName(), Plugin.GetPluginFilePath().string(), Plugin.GetPluginState() == Earendil::Plugin::PluginState::LOADED, Plugin.GetManifest().PluginCompatibleVersion.ToString());
	}, nullptr);

	if (ServiceRegistry::GetInstance().GetImplementationsCount<IGraphicsService>() == 0)
	{
		LOG_ERROR_BREAK(EARENDIL_LOGGER, "No IGraphicsService implementation plugin found. Aborting application.");
		PlatformApp.RequestTermination(EXIT_FAILURE);
		return;
	}

	CommandRecorder recorder{};
	recorder.EmplaceCommand<Commands::Core::CommandProfilingEventMarker>(std::string_view("Debug command 1!!"), 1u, std::string("MARKER NAME 1"), Commands::Core::ProfilingEventType::MARKER);
	recorder.EmplaceCommand<Commands::Core::CommandProfilingEventMarker>(std::string_view("Debug command 2!!"), 1u, std::string("MARKER NAME 2"), Commands::Core::ProfilingEventType::MARKER);
	recorder.EmplaceCommand<Commands::Core::CommandProfilingEventMarker>(std::string_view("Debug command 3!!"), 1u, std::string("MARKER NAME 3"), Commands::Core::ProfilingEventType::MARKER);
	recorder.ForEachCommand([](CommandHeader& Header, std::span<std::byte> PacketData, std::string_view CommandDebugName, void *UserData) static {
		LOG_INFO(EARENDIL_LOGGER, "Command type : {}, command name : {}, packet size in bytes : {}.", Header.TypeID, CommandDebugName, Header.PacketSizeInBytes);
	}, nullptr);
	recorder.Reset();
	IGraphicsService *const GAL{ ServiceRegistry::GetInstance().GetPreferredImplementation<IGraphicsService>() };

	if (GAL)
	{
		LOG_INFO(EARENDIL_LOGGER, "Chosen graphics API : {}.", GAL->GetAPIName());

		GAL->Setup(true);
		GraphicsProfiler::Initialize();

		// Print found graphics devices infos
		for (std::size_t i{ 0 }; i < GAL->GetGraphicsDevicesCount(); ++i)
		{
			const std::shared_ptr<IGraphicsDevice> device{ GAL->GetGraphicsDeviceByIndex(i) };
			ASSERT_N_EQUAL(device, nullptr);
			LOG_INFO(EARENDIL_LOGGER, "\tGraphics device [{}] : '{}' (type : {})", i, device->GetDeviceName(), fmt::underlying(device->GetDeviceType()));
			const GraphicsDeviceMemory memory_info{ device->GetCurrentMemoryInfo() };
			LOG_INFO(EARENDIL_LOGGER, "\t\t\tDedicated Device Memory (VRAM) : {}b", memory_info.DedicatedDeviceMemory);
			LOG_INFO(EARENDIL_LOGGER, "\t\t\tReserved System Memory for Device : {}b", memory_info.ReservedSystemMemory);
			LOG_INFO(EARENDIL_LOGGER, "\t\t\tShared (RAM CPU/GPU) Memory : {}b", memory_info.SharedSystemMemory);
			LOG_INFO(EARENDIL_LOGGER, "\t\t\tUMA : {}", memory_info.IsUMA);
			if (memory_info.DeviceLocalMemorySegment.has_value())
			{
				const ProcessGraphicsMemoryUsage local_memory{ memory_info.DeviceLocalMemorySegment.value() };
				LOG_INFO(EARENDIL_LOGGER, "\t\t\tProcess memory : {}/{}b", local_memory.ProcessUsedMemory, local_memory.ProcessMaxMemory);
				LOG_INFO(EARENDIL_LOGGER, "\t\t\tProcess reservation memory : {}/{}b", local_memory.ProcessUsedMemoryForReservation, local_memory.ProcessMaxMemoryForReservation);
			}
			else
			{
				LOG_INFO(EARENDIL_LOGGER, "\t\t\tNo local memory segment.");
			}

			if (memory_info.SystemSharedMemorySegment.has_value())
			{
				const ProcessGraphicsMemoryUsage shared_memory{ memory_info.SystemSharedMemorySegment.value() };
				LOG_INFO(EARENDIL_LOGGER, "\t\t\tProcess memory : {}/{}b", shared_memory.ProcessUsedMemory, shared_memory.ProcessMaxMemory);
				LOG_INFO(EARENDIL_LOGGER, "\t\t\tProcess reservation memory : {}/{}b", shared_memory.ProcessUsedMemoryForReservation, shared_memory.ProcessMaxMemoryForReservation);
			}
			else
			{
				LOG_INFO(EARENDIL_LOGGER, "\t\t\tNo shared memory segment.");
			}
		}

		if (std::shared_ptr<IGraphicsDevice> software_device{ GAL->GetSoftwareGraphicsDevice() })
		{
			LOG_INFO(EARENDIL_LOGGER, "\tSoftware Graphics device : '{}' (type : {})", software_device->GetDeviceName(), fmt::underlying(software_device->GetDeviceType()));
		}
		else
		{
			LOG_INFO(EARENDIL_LOGGER, "\tNo software graphics device available.");
		}

		GAL->Initialize();

		const std::shared_ptr<IGraphicsDevice> used_device{ GAL->GetUsedGraphicsDevice() };
		if (used_device)
		{
			LOG_INFO(EARENDIL_LOGGER, "Used graphics device : '{}' (LUID : {}).", used_device->GetDeviceName(), used_device->GetLUID());
			const std::size_t output_count{ used_device->GetGraphicsOutputDevicesCount() };
			LOG_INFO(EARENDIL_LOGGER, "Connected outputs (count : {}) :", output_count);
			for (std::size_t output_index{ 0 }; output_index < output_count; ++output_index)
			{
				std::shared_ptr<IGraphicsOutputDevice> output_device{ used_device->GetGraphicsOutputDeviceByIndex(output_index) };
				ASSERT_N_EQUAL(output_device, nullptr);
				LOG_INFO(EARENDIL_LOGGER, "\t[{}] {} | {} (active on desktop : {}, supports hardware overlay/composition : {}, valid for display (monitor handle valid + active on desktop) : {})", output_index, output_device->GetName(), output_device->GetUniqueId(), output_device->IsCurrentlyActive(), output_device->SupportsHardwareMultiplaneOverlayComposition(), output_device->CanDisplay());
				
				const DisplayColorProperties color_properties{ output_device->GetDisplayColorimetry().ValidValue() };
				const bool is_currently_hdr{ IsHDRStandardHDR(color_properties.HDRMode.value_or(HDRStandard::SDR)) };
				LOG_INFO(EARENDIL_LOGGER, "\t [CURRENT] ColorSpace : {}, BitsPerChannel : {}, HDR : {}", fmt::underlying(color_properties.DisplayKnownColorSpace.value_or(ColorSpace::SRGB)), color_properties.BitsPerChannel.value_or(0), is_currently_hdr);
				

				std::vector<HDRStandard> supported_hdr{ output_device->GetSupportedHDRStandards() };
				if (supported_hdr.empty())
				{
					// If no HDR standard is supported, then the output device can not be in HDR mode
					ASSERT_EQUAL(is_currently_hdr, false);
					LOG_INFO(EARENDIL_LOGGER, "\t No HDR standard supported.");
				}
				else
				{
					for (HDRStandard hdr_standard : supported_hdr)
					{
						LOG_INFO(EARENDIL_LOGGER, "\t -> HDR STANDARD SUPPORTED : {}", fmt::underlying(hdr_standard));
					}
				}

				// TEMP

				IDisplayManagementService::ContextCompatibilityType context{
					.GraphicsDevice = *used_device.get(),
					.OutputDevice = output_device.get()
				};

				// First query the IDisplayManagementService
				// TODO : this will be common to several implementations, in the future move to base class or create helper methods
				std::vector<IDisplayManagementService*> display_management{ ServiceRegistry::GetInstance().GetCompatibleImplementations<IDisplayManagementService>(context) };
				

				const MonitorHandle monitor_handle{ output_device->GetConnectedMonitorHandle() };
				if (monitor_handle)
				{
					for (IDisplayManagementService *const service : display_management)
					{
						ASSERT_N_EQUAL(service, nullptr);
						std::ignore = service->SetHDRDisplayMode(monitor_handle, HDRStandard::HDR10_PLUS_GAMING);
					}
				}

				auto display_format_modes_support = [GAL, output_device](ResourceFormatLayout Layout) -> void {
					LOG_INFO(EARENDIL_LOGGER, "Format : {}", GAL->GetFormatInfo(Layout).GetName());
					const ResourceFormat format{ .FormatLayout = Layout, .ValueType = ResourceFormatValueFlags::SRGB };
					const std::vector<DisplayMode> display_modes{ output_device->GetAllSupportedDisplayModes(format) };
					for (const DisplayMode& mode : display_modes)
					{
						// Some graphics API or hardware drivers might return some display modes with invalid (= 0) resolutions or refresh rates
						// This is just to indicate that the resource format is supported
						if (mode.IsRefreshRateValid() && mode.IsResolutionValid())
						{
							LOG_INFO(EARENDIL_LOGGER, "\t\t DisplayMode : {}x{} (ratio : {}), refresh rate {}/{} ({}), scanline mode : {}.", mode.Width, mode.Height, mode.GetAspectRatio(), mode.RefreshRateRational.first, mode.RefreshRateRational.second, RefreshRateToString(mode.RefreshRateRational, true), fmt::underlying(mode.Scanline));
						}
						else
						{
							LOG_INFO(EARENDIL_LOGGER, "\t\t Dummy DisplayMode. Format supported.");
						}
					}

					if (!display_modes.empty())
					{
						Earendil::Result<DisplayMode, std::string> best_mode{ output_device->GetBestSupportedDisplayMode(format) };
						if (best_mode.IsError())
						{
							LOG_ERROR(EARENDIL_LOGGER, "Could not get best supported DisplayMode : '{}'.", best_mode.ErrorValue());
						}
						else if (best_mode.ValidValue().IsRefreshRateValid() && best_mode.ValidValue().IsResolutionValid())
						{
							LOG_INFO(EARENDIL_LOGGER, "\t\t BEST DisplayMode : {}x{} (ratio : {}), refresh rate {}/{}, scanline mode : {}.", best_mode.ValidValue().Width, best_mode.ValidValue().Height, best_mode.ValidValue().GetAspectRatio(), best_mode.ValidValue().RefreshRateRational.first, best_mode.ValidValue().RefreshRateRational.second, fmt::underlying(best_mode.ValidValue().Scanline));
						}
						else
						{
							LOG_INFO(EARENDIL_LOGGER, "\t\t BEST Dummy DisplayMode. Format supported.");
						}

						Earendil::Result<DisplayMode, std::string> matching_fullhd_mode{ output_device->GetMatchingSupportedModeBestRefreshRate(1920u, 1080u, ResourceFormat{.FormatLayout = ResourceFormatLayout::R8G8B8A8, .ValueType = ResourceFormatValueFlags::UNORM }) };
						if (matching_fullhd_mode.IsError())
						{
							LOG_ERROR(EARENDIL_LOGGER, "Could not get full HD supported DisplayMode : '{}'.", matching_fullhd_mode.ErrorValue());
						}
						else if (matching_fullhd_mode.ValidValue().IsRefreshRateValid() && matching_fullhd_mode.ValidValue().IsResolutionValid())
						{
							LOG_INFO(EARENDIL_LOGGER, "\t\t Matching full HD DisplayMode : {}x{} (ratio : {}), refresh rate {}/{}, scanline mode : {}.", matching_fullhd_mode.ValidValue().Width, matching_fullhd_mode.ValidValue().Height, matching_fullhd_mode.ValidValue().GetAspectRatio(), matching_fullhd_mode.ValidValue().RefreshRateRational.first, matching_fullhd_mode.ValidValue().RefreshRateRational.second, fmt::underlying(matching_fullhd_mode.ValidValue().Scanline));
						}
						else
						{
							LOG_INFO(EARENDIL_LOGGER, "\t\t Matching full HD Dummy DisplayMode. Format supported.");
						}
					}
				};
				FOREACH_ResourceFormat(display_format_modes_support);
			}
		}
		else
		{
			LOG_WARN(EARENDIL_LOGGER, "After initialization, no graphics device was selected.");
		}

		const WindowHandle window{ GetPlatformApplication().GetWindowHandle() };
		ASSERT_N_EQUAL(window, nullptr);

		const SwapChainCreationSettings Settings
		{
			.BufferSettings = { 1024, 1024, 2, ResourceFormatLayout::R8G8B8A8, ResourceFormatValueFlags::UNORM },
			.ScreenState = ScreenMode::WINDOWED,
			.Scaling = SwapChainScalingMode::NO_STRETCH,
			.PresentType = SwapChainPresentType::SWAP_FLIP_PERSIST_BACK,
			.Alpha = SwapChainAlphaMode::IGNORE_ALPHA,
			.CreationFlags = static_cast<std::underlying_type_t<SwapChainCreationFlags>>(SwapChainCreationFlags::ALLOW_TEARING_IF_SUPPORTED | SwapChainCreationFlags::ALLOW_CHANGE_FULLSCREEN_STATE | SwapChainCreationFlags::WAIT_FOR_PRESENT),
			.RestrictedOutput = {},
			.Window = window
		};

		SwapChain = GAL->CreateSwapChain(Settings);
		SwapChain->SetLowestLatencyMaxQueuedFramesLimit();

		if (auto logical_device{ GAL->GetGraphicsLogicalDevice().lock() })
		{
			Resources::BufferCreationDesc buffer_desc{ "TestBuffer", 1024 };
			auto result_buffer{ logical_device.get()->GetResourceManager().CreateResource(buffer_desc) };
			if (result_buffer.IsError())
			{
				LOG_ERROR_BREAK(EARENDIL_LOGGER, "{}", result_buffer.ErrorValue());
			}
			else
			{
				Resources::BufferHandle buffer_handle{ result_buffer.ValidValue() };
				ASSERT(buffer_handle.IsValid());
			}
		}
	}
	else
	{
		LOG_ERROR_BREAK(EARENDIL_LOGGER, "No valid IGraphicsService implementation plugin found. Aborting application.");
		PlatformApp.RequestTermination(EXIT_FAILURE);
		return;
	}
}

void ApplicationLoop::OnBeforeRenderFrame()
{
	IGraphicsService *GAL{ ServiceRegistry::GetInstance().GetPreferredImplementation<IGraphicsService>() };

	if (GAL)
	{
		GAL->BeforeRenderFrame();
		if (SwapChain && (tick % 250) == 0)
		{
			SwapChain->SetFullScreenState(tick % 500 > 0 ? ScreenMode::FULLSCREEN : ScreenMode::WINDOWED, nullptr);
			LOG_INFO(EARENDIL_LOGGER, "Swapchain was created. maxium number of queued frames allowed : {}.", SwapChain->GetMaxQueuedFramesLimit());
		}

		auto window{ ServiceRegistry::GetInstance().GetPreferredImplementation<IWindowService>()->GetWindow(GetPlatformApplication().GetWindowHandle()) };
		window->AlertDrawAttention(WindowAlertAttention::UNTIL_FOCUSED);
		tick++;
	}
}

void ApplicationLoop::OnRenderFrame()
{
	// SCOPED_GRAPHICS_GPU_EVENT("RenderFrame");
	SCOPED_GRAPHICS_CPU_EVENT("RenderFrame");
	GraphicsProfiler::SetCPUMarker("RenderFrameMarker");
	// GraphicsProfiler::SetGPUMarker("RenderFrameMarker");
	SwapChain->WaitBlockingOnLastPresentFinished();
	const std::size_t present_count{ SwapChain->GetPresentCount() };
	LOG_DEBUG(EARENDIL_LOGGER, "Presenting frame {} (current present count : {}).", tick, present_count);
	SwapChain->Present();
	LOG_DEBUG(EARENDIL_LOGGER, "Presented frame {} (current present count : {}).", tick, present_count);
}

void ApplicationLoop::OnApplicationLoopDeinitialize()
{
	if (SwapChain)
	{
		LOG_INFO(EARENDIL_LOGGER, "Starting swapchain deinitialization. Waiting for last present to finish.")
		SwapChain->WaitBlockingOnLastPresentFinished();
		LOG_INFO(EARENDIL_LOGGER, "Last present finished. Destroying swapchain.");
		SwapChain = nullptr;
		LOG_INFO(EARENDIL_LOGGER, "Swapchain destroyed");
	}

	IGraphicsService *GAL{ ServiceRegistry::GetInstance().GetPreferredImplementation<IGraphicsService>() };

	if (GAL)
	{
		GAL->Deinitialize();
		GAL = nullptr;
	}

	PlatformApp.GetPluginManager().UnloadAndDestroyAllPlugins();
	// Each plugin should unregister its services and implementations
	ServiceRegistry::Shutdown();
	PlatformApp.GetPluginManager().FreeAllPlugins();
}

IPlatformApplication& ApplicationLoop::GetPlatformApplication() const
{
	return PlatformApp;
}
