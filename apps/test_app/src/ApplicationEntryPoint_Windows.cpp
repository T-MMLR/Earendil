#include <app/CommandLine.h> // CommandLine
#include <app/Application_Windows.h> // WindowsApplication

#include <graphics/Color_Windows.h>

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#include <windows.h> // HINSTANCE, LPSTR

#include <directx/d3d12.h> // D3D12_SDK_VERSION

extern "C" { _declspec(dllexport) extern const UINT D3D12SDKVersion = D3D12_SDK_VERSION; }
extern "C" { _declspec(dllexport) extern const char *D3D12SDKPath = ".\\D3D12\\"; }

_Use_decl_annotations_ int WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nShowCmd)
{
	// TODO : if WinRT is available, call winrt::init_apartment();
	std::ignore = Earendil::Windows::GetDisplayInformation2("\\\\.\\DISPLAY1");


	Earendil::App::WindowsApplication app{ Earendil::App::WindowsApplication::CreateWindowsApplications(hInstance) };

	app.Run();

	return app.GetExitCode();
}