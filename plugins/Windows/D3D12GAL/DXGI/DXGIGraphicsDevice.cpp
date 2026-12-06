#include "DXGIGraphicsDevice.h"
#include "DXGIOutputDevice.h" // DXGIOutputDevice
#include "DXGIVersion.h" // DXGI_MAX_VERSION
#include "DXGIConstants.h" // Earendil::D3D12GAL::DXGIConstants namespace
#include "../D3D12Utils.h" // D3D12_FEATURE_LEVELS
#include <common/Utils_Windows.h> // WCharStrToString, GetLastErrorCodeString
#include <common/Asserts.h> // ASSERT_N_EQUAL
#include <common/Logger.h> // LOG_DEBUG, LOG_ERROR_BREAK
#include <stringapiset.h> // WideCharToMultiByte

// d3d12.h is Windows SDK's header. directx/d3d12.h is vcpkg's DirectX-Headers port.
#include <directx/d3d12.h> // D3D12CreateDevice

#include <directx/dxcore.h>

// This also comes from the DirectX-Headers package
#include <directx/d3dx12.h> // CD3DX12FeatureSupport. This class requires the stdlib. If this is not wanted, disable its definition by defining D3DX12_NO_CHECK_FEATURE_SUPPORT_CLASS
#include <array> // std::to_array
#include <optional> // std::optional

using Microsoft::WRL::ComPtr;
using namespace Earendil::D3D12GAL;
using namespace Earendil::Graphics;

DXGIGraphicsDevice::DXGIGraphicsDevice(Microsoft::WRL::ComPtr<IDXGIAdapter1> Adapter) : Adapter{ Adapter }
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
				DeviceType = GraphicsDeviceType::SOFTWARE;
			}
			else
			{
				DeviceType = GraphicsDeviceType::HARDWARE_ANY;
			}
		}
		else
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_ADAPTER_DESC1 for device '{}' : '{}'.", GetDeviceName(), Earendil::Windows::GetLastErrorCodeString());
			DeviceType = GraphicsDeviceType::UNKNOWN;
		}

		InitializeDeviceDescription();
		InitializeDeviceFeatures();
		InitializeOutputDevices();
		InitializeVendorAndLUID();
	}
}

std::shared_ptr<IGraphicsOutputDevice> DXGIGraphicsDevice::GetGraphicsOutputDeviceByIndex(std::size_t Index) const
{
	return OutputDevices[Index];
}

std::size_t DXGIGraphicsDevice::GetGraphicsOutputDevicesCount() const
{
	return OutputDevices.size();
}

GraphicsDeviceType DXGIGraphicsDevice::GetDeviceType() const
{
	return DeviceType;
}

std::string DXGIGraphicsDevice::GetDeviceName() const
{
	return CachedDescription;
}

const GraphicsDeviceFeatures& DXGIGraphicsDevice::GetDeviceFeatures() const
{
	return CachedDeviceFeatures;
}

GraphicsDeviceMemory DXGIGraphicsDevice::GetCurrentMemoryInfo() const
{
	ASSERT_N_EQUAL(Adapter, nullptr);

	GraphicsDeviceMemory memory_info{};
	// UMA support has to be retrieved from GraphicsDeviceFeatures
	memory_info.IsUMA = GetDeviceFeatures().IsUMA.GetValue().value_or(false);

	memory_info.DeviceLocalMemorySegment.reset();
	memory_info.SystemSharedMemorySegment.reset();
	
#if DXGI_MAX_VERSION >= 4
	Microsoft::WRL::ComPtr<IDXGIAdapter3> adapter_3{ nullptr };
	if (SUCCEEDED(Adapter->QueryInterface(adapter_3.GetAddressOf())))
	{
		DXGI_QUERY_VIDEO_MEMORY_INFO info;
		if (FAILED(adapter_3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_QUERY_VIDEO_MEMORY_INFO for LOCAL memory segment of device '{}' : '{}'.", GetDeviceName(), Earendil::Windows::GetLastErrorCodeString());
		}
		else
		{
			memory_info.DeviceLocalMemorySegment = ProcessGraphicsMemoryUsage{
				.ProcessMaxMemory = info.Budget,
				.ProcessUsedMemory = info.CurrentUsage,
				.ProcessMaxMemoryForReservation = info.AvailableForReservation,
				.ProcessUsedMemoryForReservation = info.CurrentReservation
			};
		}

		if (FAILED(adapter_3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL, &info)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_QUERY_VIDEO_MEMORY_INFO for NON LOCAL (shared CPU/GPU) memory segment of device '{}' : '{}'.", GetDeviceName(), Earendil::Windows::GetLastErrorCodeString());
		}
		else
		{
			memory_info.SystemSharedMemorySegment = ProcessGraphicsMemoryUsage{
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
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get DXGI_ADAPTER_DESC1 for device '{}' : '{}'.", GetDeviceName(), Earendil::Windows::GetLastErrorCodeString());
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


GraphicsDeviceVendor DXGIGraphicsDevice::GetKnownVendor() const
{
	return KnownVendorId;
}

DeviceLUID DXGIGraphicsDevice::GetLUID() const
{
	return LUID;
}


Microsoft::WRL::ComPtr<IDXGIAdapter1> DXGIGraphicsDevice::GetDXGIAdapter() const
{
	return Adapter;
}

std::optional<::D3D_FEATURE_LEVEL> DXGIGraphicsDevice::GetHighestSupportedD3DFeatureLevel() const
{
	return HighestSupportedD3D12FeatureLevel;
}

bool DXGIGraphicsDevice::SupportsEnhancedBarriers() const
{
	return SupportsEnhancedBarriersAPI;
}

void DXGIGraphicsDevice::InitializeDeviceFeatures()
{
	ASSERT_N_EQUAL(Adapter, nullptr);

	CachedDeviceFeatures.Reset();


	// Reset
	HighestSupportedD3D12FeatureLevel.reset();
	
	// Start from the highest feature level
	for (const D3D_FEATURE_LEVEL D3D12FeatureLevel : D3D12_FEATURE_LEVELS)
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
			CD3DX12FeatureSupport FeatureSupport{};
			if (FAILED(FeatureSupport.Init(Device.Get())))
			{
				LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Initialize CD3DX12FeatureSupport from D3D12 temporary device to check support for device '{}' : '{}'.", GetDeviceName(), Earendil::Windows::GetLastErrorCodeString());
			}

			// See how it is used in DirectX-Headers test code : https://github.com/microsoft/DirectX-Headers/blob/main/test/feature_check_test.cpp

			CachedDeviceFeatures.SupportsDoubleFloat.Set(FeatureSupport.DoublePrecisionFloatShaderOps());
			CachedDeviceFeatures.SupportsOutputMergerLogicOp.Set(FeatureSupport.OutputMergerLogicOp());
			switch (FeatureSupport.MinPrecisionSupport())
			{
			case D3D12_SHADER_MIN_PRECISION_SUPPORT_16_BIT:
				CachedDeviceFeatures.MinimumSupportedShaderPrecision.Set(FloatingPointPrecision::FP_HALF_16_BITS);
				break;
			case D3D12_SHADER_MIN_PRECISION_SUPPORT_10_BIT:
				CachedDeviceFeatures.MinimumSupportedShaderPrecision.Set(FloatingPointPrecision::FP_10_BITS);
				break;
			default:
				CachedDeviceFeatures.MinimumSupportedShaderPrecision.Set(FloatingPointPrecision::FP_SINGLE_32_BITS);
			}

			CachedDeviceFeatures.SupportsShaderStencilRefAccess.Set(FeatureSupport.PSSpecifiedStencilRefSupported());
			CachedDeviceFeatures.SupportsShaderTypedUAVLoad.Set(FeatureSupport.TypedUAVLoadAdditionalFormats());
			CachedDeviceFeatures.SupportsRasterizerOrderedViews.Set(FeatureSupport.ROVsSupported());
			CachedDeviceFeatures.IsUMA.Set(FeatureSupport.UMA());
			// TODO : use FeatureSupport.MaxSupportedFeatureLevel()
#endif
			CachedDeviceFeatures.MaxSwapChainBufferCount.Set(DXGI_MAX_SWAP_CHAIN_BUFFERS);
			// Assume multisampling supported
			CachedDeviceFeatures.SupportsMultisampling.Set(true);
			// TODO : maybe fallback to the old D3D-style CheckFeatureSupport

			CachedDeviceFeatures.HardwareNodeCount.Set(Device->GetNodeCount());
			CachedDeviceFeatures.TileBasedRenderer.Set(FeatureSupport.TileBasedRenderer(0));
			// Always true for D3D12, whether using the Enhanced Barrier API or the legagcy barriers
			CachedDeviceFeatures.SupportsSplitResourceBarriers.Set(true);

			// EnhancedBarriersSupported from D3D12_FEATURE_D3D12_OPTIONS12
			SupportsEnhancedBarriersAPI = FeatureSupport.EnhancedBarriersSupported();

			return;
		}
		else
		{
			// Don't log error, if D3D12CreateDevice fails, just a debug message
			// TODO : map D3D_FEATURE_LEVEL to string
			LOG_DEBUG(DXGIConstants::DXGI_LOGGER, "Could not create D3D12 device using D3D12CreateDevice (feature level {}) on adapter '{}' : '{}'.", static_cast<int>(D3D12FeatureLevel), GetDeviceName(), Earendil::Windows::GetLastErrorCodeString());
			continue;
		}
	}

	// If we reach this, it means that no supported D3D12 feature level was found
}

void DXGIGraphicsDevice::InitializeDeviceDescription()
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

void DXGIGraphicsDevice::InitializeOutputDevices()
{
	ASSERT_N_EQUAL(Adapter, nullptr);

	OutputDevices.clear();

	// For a software WARP adapter, EnumOutputs will always return DXGI_ERROR_NOT_FOUND. In that case, don't log error, and early return.
	if (GetDeviceType() == GraphicsDeviceType::SOFTWARE)
	{
		ASSERT(!CachedDescription.empty());
		LOG_DEBUG("Requested initialization of output devices for software graphics device '{}', unsupported.", CachedDescription);
		return;
	}

	Microsoft::WRL::ComPtr<IDXGIOutput> output{ nullptr };
	for (UINT i{ 0 }; Adapter->EnumOutputs(i, output.GetAddressOf()) != DXGI_ERROR_NOT_FOUND; i++)
	{
		OutputDevices.emplace_back(std::make_shared<DXGIOutputDevice>(output, *this));
	}
}

void DXGIGraphicsDevice::InitializeVendorAndLUID()
{
	ASSERT_N_EQUAL(Adapter, nullptr);
	// Check that this method was only called once for this instance
	ASSERT_EQUAL(KnownVendorId, GraphicsDeviceVendor::UNKNOWN);
	ASSERT_EQUAL(LUID, INVALID_LUID);

	using namespace Earendil::Graphics;
	using namespace Earendil::D3D12GAL::DXGIConstants;

	DXGI_ADAPTER_DESC desc{};
	if (SUCCEEDED(Adapter->GetDesc(&desc)))
	{
		static constexpr ::DWORD DWORD_MAX_VALUE{ 0xFFFFFFFF };
		LUID = (static_cast<DeviceLUID>(desc.AdapterLuid.LowPart) & DWORD_MAX_VALUE) | (static_cast<DeviceLUID>(desc.AdapterLuid.HighPart) << (sizeof(desc.AdapterLuid.HighPart) * 8));
		switch (static_cast<KnownDXGIVendorId>(desc.VendorId))
		{
		case KnownDXGIVendorId::AMD:
			KnownVendorId = GraphicsDeviceVendor::AMD;
			break;
		case KnownDXGIVendorId::NVIDIA:
			KnownVendorId = GraphicsDeviceVendor::NVIDIA;
			break;
		case KnownDXGIVendorId::INTEL:
			KnownVendorId = GraphicsDeviceVendor::INTEL;
			break;
		case KnownDXGIVendorId::MICROSOFT:
			KnownVendorId = GraphicsDeviceVendor::MICROSOFT;
			break;
		case KnownDXGIVendorId::ARM:
			KnownVendorId = GraphicsDeviceVendor::ARM;
			break;
		case KnownDXGIVendorId::BROADCOM:
			KnownVendorId = GraphicsDeviceVendor::BROADCOM;
			break;
		case KnownDXGIVendorId::QUALCOMM:
			KnownVendorId = GraphicsDeviceVendor::QUALCOMM;
			break;
		case KnownDXGIVendorId::APPLE:
			KnownVendorId = GraphicsDeviceVendor::APPLE;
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