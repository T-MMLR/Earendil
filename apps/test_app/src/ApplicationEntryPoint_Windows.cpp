#include <app/CommandLine.h> // CommandLine
#include <app/Application_Windows.h> // WindowsApplication

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#include <windows.h> // HINSTANCE, LPSTR

#include <cstdlib> // EXIT_SUCCESS, EXIT_FAILURE

_Use_decl_annotations_ int WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nShowCmd)
{
	// Earendil::Result<Earendil::App::WindowsApplication, std::string> Result{ std::move(Earendil::App::WindowsApplication::CreateWindowsApplications(hInstance)) };

	/*if (Result.IsError())
	{
		// TODO : log error from Result.ErrorValue()
		return EXIT_FAILURE;
	}*/


	// fuck this...
	Earendil::App::WindowsApplication app{ /*std::move(Result).ValidValue()*/ Earendil::App::WindowsApplication::CreateWindowsApplications(hInstance) };

	app.Run();

	return app.GetExitCode();
}