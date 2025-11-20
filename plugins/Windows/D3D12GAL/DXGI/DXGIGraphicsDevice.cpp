#include "DXGIGraphicsDevice.h"
#include "DXGIOutputDevice.h" // DXGIOutputDevice
#include "DXGIVersion.h" // DXGI_MAX_VERSION
#include "DXGIConstants.h" // Earendil::D3D12GAL::DXGIConstants namespace
#include <common/Utils_Windows.h> // WCharStrToString, GetLastErrorCodeString
#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_DEBUG, LOG_ERROR_BREAK
#include <stringapiset.h> // WideCharToMultiByte

// d3d12.h is Windows SDK's header. directx/d3d12.h is vcpkg's DirectX-Headers port.
#include <directx/d3d12.h> // D3D12CreateDevice

#include <directx/dxcore.h>

// This also comes from the DirectX-Headers package
#include <directx/d3dx12.h> // CD3DX12FeatureSupport. This class requires the stdlib. If this is not wanted, disable its definition by defining D3DX12_NO_CHECK_FEATURE_SUPPORT_CLASS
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

		DXGI_ADAPTER_DESC1 adapter_desc;
		if (SUCCEEDED(Adapter->GetDesc1(&adapter_desc)))
		{
			if (adapter_desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE || (adapter_desc.VendorId == static_cast<UINT>(DXGIConstants::KnownDXGIVendorId::MICROSOFT) && adapter_desc.DeviceId == DXGIConstants::DEVICE_ID_MICROSOFT_BASIC_RENDER_DRIVER))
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
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_ADAPTER_DESC1 for device '{}' : '{}'.", GetDeviceDescription(), Earendil::Windows::GetLastErrorCodeString());
			DeviceType = Earendil::Graphics::GraphicsDeviceType::UNKNOWN;
		}

		InitializeDeviceDescription();
		InitializeDeviceFeatures();
		InitializeOutputDevices();
		InitializeVendorAndLUID();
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

const Earendil::Graphics::GraphicsDeviceFeatures& Earendil::D3D12GAL::DXGIGraphicsDevice::GetDeviceFeatures() const
{
	return CachedDeviceFeatures;
}

Earendil::Graphics::GraphicsDeviceMemory Earendil::D3D12GAL::DXGIGraphicsDevice::GetCurrentMemoryInfo() const
{
	ASSERT_N_EQUAL(Adapter, nullptr);

	Earendil::Graphics::GraphicsDeviceMemory memory_info{};
	// UMA support has to be retrieved from GraphicsDeviceFeatures
	memory_info.IsUMA = GetDeviceFeatures().IsUMA.GetValue().value_or(false);

	memory_info.DeviceLocalMemorySegmentInfo.reset();
	memory_info.SystemSharedMemorySegmentInfo.reset();
	
#if DXGI_MAX_VERSION >= 4
	Microsoft::WRL::ComPtr<IDXGIAdapter3> adapter_3{ nullptr };
	if (SUCCEEDED(Adapter->QueryInterface(adapter_3.GetAddressOf())))
	{
		DXGI_QUERY_VIDEO_MEMORY_INFO info;
		// TODO : do this for local and non local memory
		if (FAILED(adapter_3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_QUERY_VIDEO_MEMORY_INFO for LOCAL memory segment of device '{}' : '{}'.", GetDeviceDescription(), Earendil::Windows::GetLastErrorCodeString());
		}
		else
		{
			memory_info.DeviceLocalMemorySegmentInfo = Earendil::Graphics::ProcessGraphicsDeviceMemory{
				.ProcessMaxMemory = info.Budget,
				.ProcessUsedMemory = info.CurrentUsage,
				.ProcessMaxMemoryForReservation = info.AvailableForReservation,
				.ProcessUsedMemoryForReservation = info.CurrentReservation
			};
		}

		if (FAILED(adapter_3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL, &info)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_QUERY_VIDEO_MEMORY_INFO for NON LOCAL (shared CPU/GPU) memory segment of device '{}' : '{}'.", GetDeviceDescription(), Earendil::Windows::GetLastErrorCodeString());
		}
		else
		{
			memory_info.SystemSharedMemorySegmentInfo = Earendil::Graphics::ProcessGraphicsDeviceMemory{
				.ProcessMaxMemory = info.Budget,
				.ProcessUsedMemory = info.CurrentUsage,
				.ProcessMaxMemoryForReservation = info.AvailableForReservation,
				.ProcessUsedMemoryForReservation = info.CurrentReservation
			};
		}
	}
#endif

	DXGI_ADAPTER_DESC1 desc_1;
	if (FAILED(Adapter->GetDesc1(&desc_1)))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_ADAPTER_DESC1 for device '{}' : '{}'.", GetDeviceDescription(), Earendil::Windows::GetLastErrorCodeString());
		memory_info.DedicatedDeviceMemory = 0;
		memory_info.ReservedSystemMemory = 0;
		memory_info.SharedSystemMemory = 0;
	}
	else
	{
		memory_info.DedicatedDeviceMemory = desc_1.DedicatedVideoMemory;
		memory_info.ReservedSystemMemory = desc_1.DedicatedSystemMemory;
		memory_info.SharedSystemMemory = desc_1.SharedSystemMemory;
	}

	return memory_info;
}


Earendil::Graphics::GraphicsDeviceVendor Earendil::D3D12GAL::DXGIGraphicsDevice::GetKnownVendor() const
{
	return KnownVendorId;
}

Earendil::Graphics::DeviceLUID Earendil::D3D12GAL::DXGIGraphicsDevice::GetLUID() const
{
	return Earendil::Graphics::DeviceLUID();
}


Microsoft::WRL::ComPtr<IDXGIAdapter1> Earendil::D3D12GAL::DXGIGraphicsDevice::GetDXGIAdapter() const
{
	return Adapter;
}

std::optional<D3D_FEATURE_LEVEL> Earendil::D3D12GAL::DXGIGraphicsDevice::GetHighestSupportedD3DFeatureLevel() const
{
	return HighestSupportedD3D12FeatureLevel;
}

void Earendil::D3D12GAL::DXGIGraphicsDevice::InitializeDeviceFeatures()
{
	ASSERT_N_EQUAL(Adapter, nullptr);

	CachedDeviceFeatures.Reset();

	// Start from the highest feature level
	constexpr std::array<const D3D_FEATURE_LEVEL, 3> D3D12FeatureLevels{ D3D_FEATURE_LEVEL_12_2, D3D_FEATURE_LEVEL_12_1, D3D_FEATURE_LEVEL_12_0 };

	// Reset
	HighestSupportedD3D12FeatureLevel = std::nullopt;

	for (const D3D_FEATURE_LEVEL D3D12FeatureLevel : D3D12FeatureLevels)
	{
		ComPtr<ID3D12Device> Device{ nullptr };
		if (SUCCEEDED(D3D12CreateDevice(Adapter.Get(), D3D12FeatureLevel, IID_PPV_ARGS(Device.GetAddressOf()))))
		{
			// Since feature levels are from the highest to the lowest, only assign the first one that matches
			HighestSupportedD3D12FeatureLevel = D3D12FeatureLevel;

			// Old D3D API : Device->CheckFeatureSupport()
			// Long, cumbersome, need to do some verbose error checking
			// See : https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ne-d3d12-d3d12_feature


			// I chose to use D3DX12 utility features, from d3dx12.h

			// This class uses the stdlib internally. If this isn't supported, define D3DX12_NO_CHECK_FEATURE_SUPPORT_CLASS
			// before including d3dx12.h, and this class won't be defined.
#ifndef D3DX12_NO_CHECK_FEATURE_SUPPORT_CLASS
			CD3DX12FeatureSupport FeatureSupport;
			if (FAILED(FeatureSupport.Init(Device.Get())))
			{
				LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Initialize CD3DX12FeatureSupport from D3D12 temporary device to check support for device '{}' : '{}'.", GetDeviceDescription(), Earendil::Windows::GetLastErrorCodeString());
			}

			// See how it is used in DirectX-Headers test code : https://github.com/microsoft/DirectX-Headers/blob/main/test/feature_check_test.cpp

			CachedDeviceFeatures.SupportsDoubleFloat.Set(FeatureSupport.DoublePrecisionFloatShaderOps());
			CachedDeviceFeatures.SupportsOutputMergerLogicOp.Set(FeatureSupport.OutputMergerLogicOp());
			switch (FeatureSupport.MinPrecisionSupport())
			{
			case D3D12_SHADER_MIN_PRECISION_SUPPORT_16_BIT:
				CachedDeviceFeatures.MinimumSupportedShaderPrecision.Set(Earendil::Graphics::FloatingPointPrecision::FP_HALF_16_BITS);
				break;
			case D3D12_SHADER_MIN_PRECISION_SUPPORT_10_BIT:
				CachedDeviceFeatures.MinimumSupportedShaderPrecision.Set(Earendil::Graphics::FloatingPointPrecision::FP_10_BITS);
				break;
			default:
				CachedDeviceFeatures.MinimumSupportedShaderPrecision.Set(Earendil::Graphics::FloatingPointPrecision::FP_SINGLE_32_BITS);
			}

			CachedDeviceFeatures.SupportsShaderStencilRefAccess.Set(FeatureSupport.PSSpecifiedStencilRefSupported());
			CachedDeviceFeatures.SupportsShaderTypedUAVLoad.Set(FeatureSupport.TypedUAVLoadAdditionalFormats());
			CachedDeviceFeatures.IsUMA.Set(FeatureSupport.UMA());
			// TODO : use FeatureSupport.MaxSupportedFeatureLevel()
#endif
			// TODO : maybe fallback to the old D3D-style CheckFeatureSupport

			CachedDeviceFeatures.HardwareNodeCount.Set(Device->GetNodeCount());
			

			return;
		}
		else
		{
			// Don't log error, if D3D12CreateDevice fails, just a debug message
			// TODO : map D3D_FEATURE_LEVEL to string
			LOG_DEBUG(DXGIConstants::DXGI_LOGGER, "Could not create D3D12 device using D3D12CreateDevice (feature level {}) on adapter '{}' : '{}'.", static_cast<int>(D3D12FeatureLevel), GetDeviceDescription(), Earendil::Windows::GetLastErrorCodeString());
			continue;
		}
	}

	// If we reach this, it means that no supported D3D12 feature level was found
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

			
			// LOG_INFO(DXGIConstants::DXGI_LOGGER, "Dedicated System Memory : {}b, Dedicated Video Memory : {}b, Shared Memory : {}b", desc_3.DedicatedSystemMemory, desc_3.DedicatedVideoMemory, desc_3.SharedSystemMemory);

			return;
		}
		else
		{
			// Log error and continue
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_ADAPTER_DESC3 from IDXGIAdapter4 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
	}
	else
	{
		// Log error and continue
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get IDXGIAdapter4 from IDXGIAdapter1 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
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
			// Log error and continue
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_ADAPTER_DESC2 from IDXGIAdapter2 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
	}
	else
	{
		// Log error and continue
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get IDXGIAdapter2 from IDXGIAdapter1 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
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
		// Log error and continue
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_ADAPTER_DESC1 from IDXGIAdapter1 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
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
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_ADAPTER_DESC from IDXGIAdapter1 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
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
		ASSERT(!CachedDescription.empty());
		LOG_DEBUG("Requested initialization of output devices for software graphics device '{}', unsupported.", CachedDescription);
		return;
	}

	Microsoft::WRL::ComPtr<IDXGIOutput> output{ nullptr };
	for (UINT i{ 0 }; Adapter->EnumOutputs(i, output.GetAddressOf()) != DXGI_ERROR_NOT_FOUND; i++)
	{
		OutputDevices.emplace_back(std::make_shared<DXGIOutputDevice>(output));
	}
}

void Earendil::D3D12GAL::DXGIGraphicsDevice::InitializeVendorAndLUID()
{
	ASSERT_N_EQUAL(Adapter, nullptr);
	// Check that this method was only called once for this instance
	ASSERT_EQUAL(KnownVendorId, Earendil::Graphics::GraphicsDeviceVendor::UNKNOWN);
	ASSERT_EQUAL(LUID, Earendil::Graphics::INVALID_LUID);

	using namespace Earendil::Graphics;
	using namespace Earendil::D3D12GAL::DXGIConstants;

	DXGI_ADAPTER_DESC desc{};
	if (SUCCEEDED(Adapter->GetDesc(&desc)))
	{
		static constexpr DWORD DWORD_MAX{ 0xFFFFFFFF };
		LUID = (static_cast<DeviceLUID>(desc.AdapterLuid.LowPart) & DWORD_MAX) | (static_cast<DeviceLUID>(desc.AdapterLuid.HighPart) << (sizeof(desc.AdapterLuid.HighPart) * 8));
		switch (static_cast<KnownDXGIVendorId>(desc.VendorId))
		{
		case KnownDXGIVendorId::AMD:
			KnownVendorId = Graphics::GraphicsDeviceVendor::AMD;
			break;
		case KnownDXGIVendorId::NVIDIA:
			KnownVendorId = Graphics::GraphicsDeviceVendor::NVIDIA;
			break;
		case KnownDXGIVendorId::INTEL:
			KnownVendorId = Graphics::GraphicsDeviceVendor::INTEL;
			break;
		case KnownDXGIVendorId::MICROSOFT:
			KnownVendorId = Graphics::GraphicsDeviceVendor::MICROSOFT;
			break;
		case KnownDXGIVendorId::ARM:
			KnownVendorId = Graphics::GraphicsDeviceVendor::ARM;
			break;
		case KnownDXGIVendorId::BROADCOM:
			KnownVendorId = Graphics::GraphicsDeviceVendor::BROADCOM;
			break;
		case KnownDXGIVendorId::QUALCOMM:
			KnownVendorId = Graphics::GraphicsDeviceVendor::QUALCOMM;
			break;
		case KnownDXGIVendorId::APPLE:
			KnownVendorId = Graphics::GraphicsDeviceVendor::APPLE;
			break;
		default:
			KnownVendorId = GraphicsDeviceVendor::UNKNOWN;
			break;
		}
	}
	else
	{
		LUID = INVALID_LUID;
		KnownVendorId = GraphicsDeviceVendor::UNKNOWN;
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_ADAPTER_DESC from IDXGIAdapter1 : '{}'.", Earendil::Windows::GetLastErrorCodeString());
	}
}