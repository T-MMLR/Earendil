#include "WinPixGraphicsProfilingService.h"

#include <common/IncludeBeforeWindowsHeaders.h>
#include <graphics/commands/ICommandList.h> // ICommandList

#include <windows.h> // HINSTANCE, WPARAM, LPARAM, LRESULT, HWND, LPCSTR

#if !defined(USE_PIX)
#define USE_PIX 1
#endif

#define PIX_USE_GPU_MARKERS_V2
#include <pix3.h>

using namespace Earendil::Graphics;

void WinPixGraphicsProfilingService::Initialize()
{
	// Useless to load WinPixEventRuntime.dll here
}

void WinPixGraphicsProfilingService::Deinitialize()
{
}

void WinPixGraphicsProfilingService::BeginCPUEvent(const std::string& EventName)
{
	::PIXBeginEvent(0, "%s", EventName.c_str());
}

void WinPixGraphicsProfilingService::EndCPUEvent(const std::string& EventName)
{
	::PIXEndEvent();
}

void WinPixGraphicsProfilingService::BeginGPUEvent(ICommandList& CommandList, const std::string& EventName)
{
	// https://devblogs.microsoft.com/pix/changes-to-pix-events-with-a-d3d-context-parameter/
#if defined(EARENDIL_DEBUG)
	// ::PIXBeginEvent<ID3D12GraphicsCommandList>(nullptr, "%s", EventName.c_str());
#else
#endif
}

void WinPixGraphicsProfilingService::EndGPUEvent(ICommandList& CommandList, const std::string& EventName)
{
}

void WinPixGraphicsProfilingService::SetCPUMarker(const std::string& MarkerName)
{
	// Documentation : https://microsoft.github.io/DirectX-Specs/d3d/D3D12PIXMarkers.html
	// Also see : https://gpuopen.com/manuals/rgp_manual/user_debug_markers/

	PIXSetMarker(PIX_COLOR_INDEX(0u), L"%s", MarkerName.c_str());
}

void WinPixGraphicsProfilingService::SetGPUMarker(ICommandList& CommandList, const std::string& MarkerName)
{
#if defined(EARENDIL_DEBUG)
	PIXSetMarker(PIX_COLOR_INDEX(0u), L"%s", MarkerName.c_str());
#else
	// PIXSetRetailMarker(PIX_COLOR_INDEX(0u), L"%s", MarkerName.c_str());
#endif
}

const std::string& WinPixGraphicsProfilingService::GetToolName() const
{
	return PIX_NAME;
}

void WinPixGraphicsProfilingService::SetStatValue(const std::string& StatName, float Value)
{
	std::wstring str{ StatName.begin(), StatName.end() };
	::LPCWSTR sw{ str.c_str() };
	PIXReportCounter(sw, Value);
}
