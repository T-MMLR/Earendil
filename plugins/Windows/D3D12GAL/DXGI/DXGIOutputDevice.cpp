#include "DXGIOutputDevice.h"

#include "DXGIVersion.h" // DXGI_MAX_VERSION
#include <common/Utils_Windows.h> // WCharStrToString

using Microsoft::WRL::ComPtr;

Earendil::D3D12GAL::DXGIOutputDevice::DXGIOutputDevice(ComPtr<IDXGIOutput> Output) : Output{Output}
{
	// TODO : assert Output != nullptr
	InitializeOutputProperties();
}

void Earendil::D3D12GAL::DXGIOutputDevice::InitializeOutputProperties()
{
	// TODO : assert Output != nullptr
#if DXGI_MAX_VERSION >= 6
	ComPtr<IDXGIOutput6> output_6{ nullptr };
	if (SUCCEEDED(Output->QueryInterface(IID_PPV_ARGS(output_6.GetAddressOf()))))
	{
		DXGI_OUTPUT_DESC1 desc_1{};
		if (SUCCEEDED(output_6->GetDesc1(&desc_1)))
		{
			this->OutputName = Earendil::Windows::WCharStrToString(desc_1.DeviceName);
			this->OutputMonitor = desc_1.Monitor;
			this->OutputDisplayRotation = DXGIRotationToMonitorRotation(desc_1.Rotation);
			// TODO : determine if desc_1.AttachedToDesktop is of any use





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
		// TODO : determine if desc.AttachedToDesktop is of any use
		this->OutputName = Earendil::Windows::WCharStrToString(desc.DeviceName);
		this->OutputMonitor = desc.Monitor;
		this->OutputDisplayRotation = DXGIRotationToMonitorRotation(desc.Rotation);
	}
	else
	{
		// TODO : log error
		this->OutputName = "UNKNOWN OUTPUT";
	}
}

void Earendil::D3D12GAL::DXGIOutputDevice::WaitForVBlank() const
{
	// TODO : assert Output != nullptr
	if (FAILED(Output->WaitForVBlank()))
	{
		// TODO : log error from GetLastError
	}
}

std::string Earendil::D3D12GAL::DXGIOutputDevice::GetName() const
{
	return OutputName;
}

Earendil::Graphics::MonitorHandle Earendil::D3D12GAL::DXGIOutputDevice::GetConnectedMonitor() const
{
	return OutputMonitor;
}

Earendil::Graphics::MonitorRotation Earendil::D3D12GAL::DXGIOutputDevice::GetMonitorRotation() const
{
	return OutputDisplayRotation;
}

Earendil::Graphics::MonitorRotation Earendil::D3D12GAL::DXGIRotationToMonitorRotation(DXGI_MODE_ROTATION DXGIRotation)
{
	switch (DXGIRotation)
	{
	case DXGI_MODE_ROTATION_ROTATE90:
		return Earendil::Graphics::MonitorRotation::ROTATION_90_DEG_CLOCKWISE;
	case DXGI_MODE_ROTATION_ROTATE180:
		return Earendil::Graphics::MonitorRotation::ROTATION_180_DEG_CLOCKWISE;
	case DXGI_MODE_ROTATION_ROTATE270:
		return Earendil::Graphics::MonitorRotation::ROTATION_270_DEG_CLOCKWISE;
	case DXGI_MODE_ROTATION_IDENTITY:
	case DXGI_MODE_ROTATION_UNSPECIFIED:
	default:
		return Earendil::Graphics::MonitorRotation::ROTATION_IDENTITY;
	}
}
