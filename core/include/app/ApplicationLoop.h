#pragma once

#ifndef EARENDIL_APP_APPLICATION_LOOP_H
#define EARENDIL_APP_APPLICATION_LOOP_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <graphics/IGraphicsService.h> // IGraphicsService
#include <graphics/ISwapChain.h> // ISwapChain

#include <memory> // std::shared_ptr, std::unique_ptr

namespace Earendil::App
{
	class IPlatformApplication;

	// TODO : move this to a window-handling specific header
	enum class WindowSizeType
	{
		UNKNOWN,
		MAXIMIZED,
		MINIMIZED
	};

	/**
	 * @brief This class is the high-level common application loop.
	 * It handles service creation, frame updates and proper deinitialization.
	 * 
	 * The ApplicationLoop is created and owned by a platform application (an instance
	 * of a class that derives from the IPlatformApplication abstract class),
	 * representing the platform-specific program low-level implementation.
	 * 
	 * You can't provide your own application loop by deriving from this class.
	 * You could, however, implement your own logic completely separately.
	 */
	class ApplicationLoop final
	{
	public:

		/**
		 * @brief The constructor for creating an ApplicationLoop instance.
		 * @param OwningApplication The low-level platform-specific application implementation, that owns this ApplicationLoop instance.
		 */
		EARENDIL_API ApplicationLoop(IPlatformApplication& OwningApplication);
		
		/**
		 * @brief This method should be called once in the lifetime of the program.
		 */
		EARENDIL_API void OnApplicationLoopInitialize();
		EARENDIL_API void OnBeforeRenderFrame();
		EARENDIL_API void OnRenderFrame();
		EARENDIL_API void OnPostRenderFrame() {};
		// Call after message WM_SIZE on Windows
		EARENDIL_API void OnResize(int NewWindowWidth, int NewWindowHeight, WindowSizeType ResizeType) {
			// TODO : if is changing mode, ignore
		};
		EARENDIL_API void OnGraphicsDeviceChanged() {};
		// Call after message WM_DISPLAYCHANGE on Windows
		// TODO : what to do with D3D12 swapchain
		// TODO : re-enumerate all displays and update their properties as their desktop rects might have changed
		EARENDIL_API void OnDisplayChanged() {};
		EARENDIL_API void OnApplicationLoopDeinitialize();

	protected:
		[[nodiscard]] IPlatformApplication& GetPlatformApplication() const;

	public:
		/**
		 * @brief The logger name of the application loop. By convention, all logger names start with the prefix "Log".
		 */
		static inline const char *const EARENDIL_LOGGER{ "LogEarendil" };


	private:
		// std::unique_ptr<IProject> Project{ nullptr };
		IPlatformApplication& PlatformApp;
		std::shared_ptr<Earendil::Service::ServiceData<Earendil::Graphics::IGraphicsService>> GraphicsService{ nullptr };
		std::shared_ptr<Earendil::Graphics::ISwapChain> SwapChain{ nullptr };
	};
}

#endif // EARENDIL_APP_APPLICATION_LOOP_H