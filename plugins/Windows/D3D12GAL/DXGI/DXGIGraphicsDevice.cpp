#include "DXGIGraphicsDevice.h"
#include "DXGIOutputDevice.h" // DXGIOutputDevice
#include "DXGIVersion.h" // DXGI_MAX_VERSION
#include "DXGIConstants.h" // Earendil::D3D12GAL::DXGIConstants namespace
#include <common/Utils_Windows.h> // WCharStrToString
#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_DEBUG
#include <stringapiset.h> // WideCharToMultiByte
#include <d3d12.h> // D3D12CreateDevice
#include <array> // std::array
#include <optional> // std::optional

using Microsoft::WRL::ComPtr;
using namespace Earendil::D3D12GAL::DXGIConstants;

Earendil::D3D12GAL::DXGIGraphicsDevice::DXGIGraphicsDevice(Microsoft::WRL::ComPtr<IDXGIAdapter1> Adapter) : Adapter{ Adapter }
{
	ASSERT_N_EQUAL(Adapter, nullptr);
	if (Adapter)
	{
		// There are two ways to detect the "Microsoft Basic Render Driver"
		// 1. GetDesc1 (or GetDesc2, GetDesc3) and check if Flags & DXGI_ADAPTER_FLAG_SOFTWARE
		// 2. GetDesc (or GetDesc1, GetDesc2, GetDesc3) and check if VendorId == 0x1414 and DeviceId == 0x8c (magic constants by Microsoft)

		// Magic constants for Microsoft's "Basic Render Driver"
		// TODO : move to a DXGI constants header
		constexpr UINT SOFTWARE_VENDOR_ID{ 0x1414 };
		constexpr UINT SOFTWARE_DEVICE_ID{ 0x8C };

		DXGI_ADAPTER_DESC1 adapter_desc;
		if (SUCCEEDED(Adapter->GetDesc1(&adapter_desc)))
		{
			if (adapter_desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE || (adapter_desc.VendorId == SOFTWARE_VENDOR_ID && adapter_desc.DeviceId == SOFTWARE_DEVICE_ID))
			{
				DeviceType = Earendil::Graphics::GraphicsDeviceType::SOFTWARE;
			}
			else
			{
				DeviceType = Earendil::Graphics::GraphicsDeviceType::HARDWARE;
			}
		}
		else
		{
			DeviceType = Earendil::Graphics::GraphicsDeviceType::UNKNOWN;
		}

		InitializeDeviceDescription();
		InitializeDeviceFeatures();
		InitializeOutputDevices();
	}
}

std::shared_ptr<Earendil::Graphics::IGraphicsOutputDevice> Earendil::D3D12GAL::DXGIGraphicsDevice::GetGraphicsOutputDeviceByIndex(std::size_t Index) const
{
	return OutputDevices[Index];
}

std::size_t Earendil::D3D12GAL::DXGIGraphicsDevice::GetGraphicsOutputDevicesCount() const
{
	return OutputDevices.size();
}

Earendil::Graphics::GraphicsDeviceType Earendil::D3D12GAL::DXGIGraphicsDevice::GetDeviceType() const
{
	return DeviceType;
}

std::string Earendil::D3D12GAL::DXGIGraphicsDevice::GetDeviceDescription() const
{
	return CachedDescription;
}

Microsoft::WRL::ComPtr<IDXGIAdapter1> Earendil::D3D12GAL::DXGIGraphicsDevice::GetDXGIAdapter() const
{
	return Adapter;
}

void Earendil::D3D12GAL::DXGIGraphicsDevice::InitializeDeviceFeatures()
{
	ASSERT_N_EQUAL(Adapter, nullptr);

	CachedDeviceFeatures.Reset();

	// Start from the highest feature level
	constexpr std::array<const D3D_FEATURE_LEVEL, 3> D3D12FeatureLevels{ D3D_FEATURE_LEVEL_12_2, D3D_FEATURE_LEVEL_12_1, D3D_FEATURE_LEVEL_12_0 };

	std::optional<D3D_FEATURE_LEVEL> HighestSupportedD3D12FeatureLevel;

	for (const D3D_FEATURE_LEVEL D3D12FeatureLevel : D3D12FeatureLevels)
	{
		ComPtr<ID3D12Device> Device{ nullptr };
		if (SUCCEEDED(D3D12CreateDevice(Adapter.Get(), D3D12FeatureLevel, IID_PPV_ARGS(Device.GetAddressOf()))))
		{
			// Since feature levels are from the highest to the lowest, only assign the first one that matches
			HighestSupportedD3D12FeatureLevel = D3D12FeatureLevel;

			// TODO : use Device->CheckFeatureSupport()

			return;
		}
		else
		{
			// Don't log error, if D3D12CreateDevice fails
			// TODO : map D3D_FEATURE_LEVEL to string
			LOG_DEBUG(DXGIConstants::DXGI_LOGGER, "Could not create D3D12 device using D3D12CreateDevice (feature level {}) on adapter '{}' : '{}'.", static_cast<int>(D3D12FeatureLevel), GetDeviceDescription(), Earendil::Windows::GetLastErrorCodeString());
			continue;
		}
	}

	
}

void Earendil::D3D12GAL::DXGIGraphicsDevice::InitializeDeviceDescription()
{
	ASSERT_N_EQUAL(Adapter, nullptr);

#if DXGI_MAX_VERSION >= 6
	ComPtr<IDXGIAdapter4> adapter_4{ nullptr };
	if (SUCCEEDED(Adapter->QueryInterface(IID_PPV_ARGS(adapter_4.GetAddressOf()))))
	{
		DXGI_ADAPTER_DESC3 desc_3{};
		if (SUCCEEDED(adapter_4->GetDesc3(&desc_3)))
		{
			CachedDescription = Earendil::Windows::WCharStrToString(desc_3.Description);
			return;
		}
		else
		{
			// TODO : log error but continue
		}
	}
	else
	{
		// TODO : log error but continue
	}
#endif

#if DXGI_MAX_VERSION >= 2
	ComPtr<IDXGIAdapter2> adapter_2{ nullptr };
	if (SUCCEEDED(Adapter->QueryInterface(IID_PPV_ARGS(adapter_2.GetAddressOf()))))
	{
		DXGI_ADAPTER_DESC2 desc_2{};
		if (SUCCEEDED(adapter_2->GetDesc2(&desc_2)))
		{
			CachedDescription = Earendil::Windows::WCharStrToString(desc_2.Description);
			return;
		}
		else
		{
			// TODO : log error but continue
		}
	}
	else
	{
		// TODO : log error but continue
	}
#endif

#if DXGI_MAX_VERSION >= 1
	DXGI_ADAPTER_DESC1 desc_1{};
	if (SUCCEEDED(Adapter->GetDesc1(&desc_1)))
	{
		CachedDescription = Earendil::Windows::WCharStrToString(desc_1.Description);
		return;
	}
	else
	{
		// TODO : log error but continue
	}
#endif

	DXGI_ADAPTER_DESC desc{};
	if (SUCCEEDED(Adapter->GetDesc(&desc)))
	{
		CachedDescription = Earendil::Windows::WCharStrToString(desc.Description);
		return;
	}
	else
	{
		// TODO : log error and return error
	}

	CachedDescription = "UNKNOWN DESCRIPTION";
}

void Earendil::D3D12GAL::DXGIGraphicsDevice::InitializeOutputDevices()
{
	ASSERT_N_EQUAL(Adapter, nullptr);

	OutputDevices.clear();

	// For a software WARP adapter, EnumOutputs will always return DXGI_ERROR_NOT_FOUND. In that case, don't log error, and early return.
	if (GetDeviceType() == Earendil::Graphics::GraphicsDeviceType::SOFTWARE)
	{
		return;
	}

	Microsoft::WRL::ComPtr<IDXGIOutput> output{ nullptr };
	for (UINT i{ 0 }; Adapter->EnumOutputs(i, output.GetAddressOf()) != DXGI_ERROR_NOT_FOUND; i++)
	{
		OutputDevices.emplace_back(std::make_shared<DXGIOutputDevice>(output));
	}
}
