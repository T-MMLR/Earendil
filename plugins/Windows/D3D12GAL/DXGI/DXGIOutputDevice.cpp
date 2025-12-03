#include "DXGIOutputDevice.h"

#include "DXGIVersion.h" // DXGI_MAX_VERSION
#include <common/Utils_Windows.h> // WCharStrToString
#include <common/Asserts.h> // ASSERT_N_EQUAL

using Microsoft::WRL::ComPtr;
using namespace Earendil::D3D12GAL;
using namespace Earendil::Graphics;

DXGIOutputDevice::DXGIOutputDevice(ComPtr<IDXGIOutput> Output) : Output{Output}
{
	ASSERT_N_EQUAL(Output, nullptr);
	InitializeOutputProperties();
}

void DXGIOutputDevice::InitializeOutputProperties()
{
#if DXGI_MAX_VERSION >= 6
	ComPtr<IDXGIOutput6> output_6{ nullptr };
	if (SUCCEEDED(Output->QueryInterface(IID_PPV_ARGS(output_6.GetAddressOf()))))
	{
		SupportsMPOHardwareComposition = output_6->SupportsOverlays();

		DXGI_OUTPUT_DESC1 desc_1{};
		if (SUCCEEDED(output_6->GetDesc1(&desc_1)))
		{
			this->OutputName = Earendil::Windows::WCharStrToString(desc_1.DeviceName);
			this->OutputMonitor = desc_1.Monitor;
			this->OutputDisplayRotation = DXGIRotationToMonitorRotation(desc_1.Rotation);
			// TODO : determine if desc_1.AttachedToDesktop is of any use
			/*
			desc_1.AttachedToDesktop can be false :
			- if the monitor is physically connected but disabled in display settings.
			- if the monitor is in standby or disconnected logically.
			- if the GPU output is available but not mapped to the desktop.
			If the monitor is on and mapped to the windows desktop, it should be true.

			Trying to set a swapchain to fullscreen exclusive on a monitor that isn't attached to desktop with IDXGISwapChain::SetFullscreenState(true, ...) will result in DXGI_ERROR_NOT_CURRENTLY_AVAILABLE.

			*/




			return;
		}
		else
		{
			// TODO : log error but continue execution
		}
	}
	else
	{
		// TODO : log error but continue execution
	}
#endif

	DXGI_OUTPUT_DESC desc{};
	if (SUCCEEDED(Output->GetDesc(&desc)))
	{
		this->OutputName = Earendil::Windows::WCharStrToString(desc.DeviceName);
		// If AttachedToDesktop is false, desc.DesktopCoordinates are undefined
		if (desc.AttachedToDesktop)
		{
			this->OutputDesktopRect = DesktopRect{
				desc.DesktopCoordinates.left,
				desc.DesktopCoordinates.bottom,
				desc.DesktopCoordinates.right,
				desc.DesktopCoordinates.top
			};
		}
		else
		{
			this->OutputDesktopRect = DesktopRect{ 0, 0, 0, 0 };
		}
		this->Active = desc.AttachedToDesktop;
		this->OutputMonitor = desc.Monitor;
		this->OutputDisplayRotation = DXGIRotationToMonitorRotation(desc.Rotation);
	}
	else
	{
		// TODO : log error
		this->OutputName = "UNKNOWN OUTPUT";
	}
}

bool DXGIOutputDevice::IsCurrentlyActive() const
{
	return Active;
}

ComPtr<IDXGIOutput> DXGIOutputDevice::GetDXGIOutput() const
{
	return Output;
}

std::optional<DesktopRect> DXGIOutputDevice::GetDesktopRect() const
{
	if (IsCurrentlyActive())
	{
		return OutputDesktopRect;
	}
	else
	{
		return std::nullopt;
	}
}

bool DXGIOutputDevice::SupportsHardwareMultiplaneOverlayComposition() const
{
	return SupportsMPOHardwareComposition;
}

void DXGIOutputDevice::WaitForVBlank() const
{
	ASSERT_N_EQUAL(Output, nullptr);
	// TODO : in the future, use https://learn.microsoft.com/en-us/windows/win32/directcomp/compositor-clock/compositor-clock
	if (FAILED(Output->WaitForVBlank()))
	{
		// TODO : log error from GetLastError
	}
}

std::string DXGIOutputDevice::GetName() const
{
	return OutputName;
}

MonitorHandle DXGIOutputDevice::GetConnectedMonitor() const
{
	return OutputMonitor;
}

MonitorRotation DXGIOutputDevice::GetMonitorRotation() const
{
	return OutputDisplayRotation;
}

MonitorRotation  Earendil::D3D12GAL::DXGIRotationToMonitorRotation(DXGI_MODE_ROTATION DXGIRotation)
{
	switch (DXGIRotation)
	{
	case DXGI_MODE_ROTATION_ROTATE90:
		return MonitorRotation::ROTATION_90_DEG_CLOCKWISE;
	case DXGI_MODE_ROTATION_ROTATE180:
		return MonitorRotation::ROTATION_180_DEG_CLOCKWISE;
	case DXGI_MODE_ROTATION_ROTATE270:
		return MonitorRotation::ROTATION_270_DEG_CLOCKWISE;
	case DXGI_MODE_ROTATION_IDENTITY:
	case DXGI_MODE_ROTATION_UNSPECIFIED:
	default:
		return MonitorRotation::ROTATION_IDENTITY;
	}
}
