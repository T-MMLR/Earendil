#include "DXGIGraphicsDevice.h"

#include "DXGIVersion.h" // DXGI_MAX_VERSION

#include <stringapiset.h> // WideCharToMultiByte

using Microsoft::WRL::ComPtr;

static std::string WCharToString(const WCHAR *WStr)
{
	if (WStr)
	{
		// Convert wide char windows string (null-terminated, hence the "-1" input size parameter) to UTF-8 multibyte char string
		// By specifying a 0 size output, the function returns the number of chars needed (including null character)
		int NumCharsIncludingNull = WideCharToMultiByte(CP_UTF8, 0, WStr, -1, NULL, 0, NULL, NULL);

		// Create a string from an empty buffer, with NumCharsIncludingNull characters reserved
		std::string str(static_cast<size_t>(NumCharsIncludingNull), 0);

		WideCharToMultiByte(CP_UTF8, 0, WStr, -1, str.data(), NumCharsIncludingNull, NULL, NULL);

		return str;
	}
	else
	{
		return "";
	}
}

Earendil::D3D12GAL::DXGIGraphicsDevice::DXGIGraphicsDevice(Microsoft::WRL::ComPtr<IDXGIAdapter1> Adapter) : Adapter{ Adapter }
{
	if (Adapter)
	{
		// There are two ways to detect the "Microsoft Basic Render Driver"
		// 1. GetDesc1 (or GetDesc2, GetDesc3) and check if Flags & DXGI_ADAPTER_FLAG_SOFTWARE
		// 2. GetDesc (or GetDesc1, GetDesc2, GetDesc3) and check if VendorId == 0x1414 and DeviceId == 0x8c (magic constants by Microsoft)

		DXGI_ADAPTER_DESC1 adapter_desc;
		if (SUCCEEDED(Adapter->GetDesc1(&adapter_desc)))
		{
			if (adapter_desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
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

		IDXGIOutput *Output{ nullptr };
		for (UINT i{ 0 }; Adapter->EnumOutputs(i, &Output) != DXGI_ERROR_NOT_FOUND; i++)
		{
			// Output->
		}
	}
}

std::shared_ptr<Earendil::Graphics::IGraphicsOutputDevice> Earendil::D3D12GAL::DXGIGraphicsDevice::GetGraphicsOutputDeviceByIndex(std::size_t Index) const
{
	return std::shared_ptr<Earendil::Graphics::IGraphicsOutputDevice>();
}

std::size_t Earendil::D3D12GAL::DXGIGraphicsDevice::GetGraphicsOutputDevicesCount() const
{
	return std::size_t();
}

Earendil::Graphics::GraphicsDeviceType Earendil::D3D12GAL::DXGIGraphicsDevice::GetDeviceType() const
{
	return Earendil::Graphics::GraphicsDeviceType();
}

std::string Earendil::D3D12GAL::DXGIGraphicsDevice::GetDeviceDescription() const
{
	return CachedDescription;
}

void Earendil::D3D12GAL::DXGIGraphicsDevice::InitializeDeviceDescription()
{
	// TODO : assert Adapter != null
#if DXGI_MAX_VERSION >= 6
	ComPtr<IDXGIAdapter4> adapter_4{ nullptr };
	if (SUCCEEDED(Adapter->QueryInterface(IID_PPV_ARGS(adapter_4.GetAddressOf()))))
	{
		DXGI_ADAPTER_DESC3 desc_3{};
		if (SUCCEEDED(adapter_4->GetDesc3(&desc_3)))
		{
			CachedDescription = WCharToString(desc_3.Description);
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
			CachedDescription = WCharToString(desc_2.Description);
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
		CachedDescription = WCharToString(desc_1.Description);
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
		CachedDescription = WCharToString(desc.Description);
		return;
	}
	else
	{
		// TODO : log error and return error
	}

	CachedDescription = "UNKNOWN DESCRIPTION";
}
