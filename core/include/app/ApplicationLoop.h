#pragma once

#ifndef EARENDIL_APP_APPLICATION_LOOP_H
#define EARENDIL_APP_APPLICATION_LOOP_H

#include <common/EarendilExport.h> // EARENDIL_API

#include <memory> // std::unique_ptr

namespace Earendil::App
{
	class IProject;
	class IApplication;

	class EARENDIL_API ApplicationLoop final
	{
	public:
		ApplicationLoop() = default;
		
		/**
		 * @brief Called once.
		 */
		void OnApplicationLoopInitialize() {};
		void OnBeforeRenderFrame() {};
		void OnRenderFrame() {};
		void OnPostRenderFrame() {};
		void OnResize(int NewWindowWidth, int NewWindowHeight) {};
		void OnGraphicsDeviceChanged() {};
		// TODO : call after message WM_DISPLAYCHANGE on Windows
		void OnDisplayChanged() {};
		void OnApplicationLoopDeinitialize() {};
	private:
		std::unique_ptr<IProject> Project{ nullptr };
		IApplication& PlatformApp;
	};
}

#endif // EARENDIL_APP_APPLICATION_LOOP_H