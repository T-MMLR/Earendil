#include "DXGISwapChain.h"

#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Utils_Windows.h> // WCharStrToString
#include <common/Logger.h> // LOG_DEBUG, LOG_ERROR_BREAK
#include "DXGIConstants.h" // Earendil::D3D12GAL::DXGIConstants namespace
#include "DXGIOutputDevice.h" // DXGIOutputDevice

using Microsoft::WRL::ComPtr;
using namespace Earendil::D3D12GAL;
using namespace Earendil::Graphics;

// IDXGISwapChain4 (dxgi1_5.h) adds SetHDRMetaData, which is deprecated because the metadata may be ignored, see recommended HDR https://learn.microsoft.com/en-us/windows/win32/direct3darticles/high-dynamic-range

DXGISwapChain::DXGISwapChain(ComPtr<IDXGISwapChain> SwapChain) : SwapChain{ SwapChain }
{
	ASSERT_N_EQUAL(SwapChain, nullptr);
}

void DXGISwapChain::SetFullScreenState(ScreenMode FullScreenMode, std::shared_ptr<IGraphicsOutputDevice> TargetDevice)
{
	const BOOL fullscreen{ FullScreenMode == Graphics::ScreenMode::FULLSCREEN };
	std::shared_ptr<DXGIOutputDevice> dxgi_output{ std::dynamic_pointer_cast<DXGIOutputDevice>(TargetDevice) };

	ComPtr<IDXGIOutput> output{ nullptr };
	if (dxgi_output)
	{
		output = dxgi_output->GetDXGIOutput();
		if (output)
		{
			// TODO : check AttachedToDesktop if fullscreen is requested
		}
	}

	// If fullscreen, can optionally specify an output (or nullptr). For windowed, output must be nullptr.
	if (FAILED(SwapChain->SetFullscreenState(fullscreen, fullscreen ? output.Get() : nullptr)))
	{
		if (output)
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Failed to set fullscreen state on swap chain for output '{}' : '{}'.", TargetDevice->GetName(), Earendil::Windows::GetLastErrorCodeString());
		}
		else
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Failed to set fullscreen state on swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
	}
	else if (fullscreen)
	{
		ASSERT_EQUAL(GetFullScreenState(), ScreenMode::FULLSCREEN);
		// TODO : call ResizeTarget and ResizeBuffers
		// SwapChain->ResizeTarget();
	}
}

ScreenMode DXGISwapChain::GetFullScreenState() const
{
	BOOL fullscreen{ false };
	if (FAILED(SwapChain->GetFullscreenState(&fullscreen, nullptr)))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Failed to get fullscreen state on swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return ScreenMode::WINDOWED;
	}
	return fullscreen ? ScreenMode::FULLSCREEN : ScreenMode::WINDOWED;
}

std::weak_ptr<IGraphicsOutputDevice> DXGISwapChain::GetCurrentMajorOutputDevice() const
{
	return std::weak_ptr<IGraphicsOutputDevice>();
}

std::size_t DXGISwapChain::GetPresentCount() const
{
	UINT present_count{ 0 };
	if (FAILED(SwapChain->GetLastPresentCount(&present_count)))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Failed to get present count on swap chain : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		return 0;
	}
	return static_cast<std::size_t>(present_count);
}

void DXGISwapChain::SetMonitorRotation(MonitorRotation NewRotation)
{
	
}

MonitorRotation DXGISwapChain::GetMonitorRotation()
{
	return MonitorRotation();
}

std::size_t DXGISwapChain::GetBackbufferIndex() const
{
	// Return member backbuffer index, assert that equals IDXGISwapChain3::GetCurrentBackBufferIndex
	return std::size_t();
}

Earendil::App::WindowHandle DXGISwapChain::GetAssociatedWindow() const
{
	return Earendil::App::WindowHandle();
}

void DXGISwapChain::ResizeSwapChain(const SwapChainBufferSettings& NewSettings)
{
}

Microsoft::WRL::ComPtr<IDXGISwapChain> DXGISwapChain::GetDXGISwapChain() const
{
	return SwapChain;
}
