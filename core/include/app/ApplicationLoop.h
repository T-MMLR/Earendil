#pragma once

#ifndef EARENDIL_APP_APPLICATION_LOOP_H
#define EARENDIL_APP_APPLICATION_LOOP_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <graphics/IGraphicsService.h> // IGraphicsService

#include <memory> // std::shared_ptr

namespace Earendil::App
{
	// class IProject;
	class IApplication;

	enum class WindowResizeType
	{
		UNKNOWN,
		MAXIMIZED,
		MINIMIZED
	};

	class ApplicationLoop final
	{
	public:
		EARENDIL_API ApplicationLoop(IApplication& OwningApplication);
		EARENDIL_API ApplicationLoop(ApplicationLoop &) = delete;
		EARENDIL_API ApplicationLoop(ApplicationLoop &&) = default;
		
		/**
		 * @brief Called once.
		 */
		EARENDIL_API void OnApplicationLoopInitialize();
		EARENDIL_API void OnBeforeRenderFrame() {};
		EARENDIL_API void OnRenderFrame() {};
		EARENDIL_API void OnPostRenderFrame() {};
		EARENDIL_API void OnResize(int NewWindowWidth, int NewWindowHeight, WindowResizeType ResizeType) {};
		EARENDIL_API void OnGraphicsDeviceChanged() {};
		// TODO : call after message WM_DISPLAYCHANGE on Windows
		EARENDIL_API void OnDisplayChanged() {};
		EARENDIL_API void OnApplicationLoopDeinitialize() {};
	private:
		// std::unique_ptr<IProject> Project{ nullptr };
		IApplication& PlatformApp;
		std::shared_ptr<Earendil::Service::Service<Earendil::Graphics::IGraphicsService>> GraphicsService{ nullptr };
	};
}

#endif // EARENDIL_APP_APPLICATION_LOOP_H