#include <graphics/Color_Windows.h>

#include <roapi.h> // RoGetActivationFactory
#include <wrl.h> // ComPtr

using namespace winrt::Windows::Graphics::Display;
using Microsoft::WRL::ComPtr;

DisplayInformation Earendil::Windows::GetDisplayInformation()
{
	auto factory{ winrt::get_activation_factory<DisplayInformation>() };
	// Query the statics interface
	IDisplayInformationStatics statics{ factory.as<IDisplayInformationStatics>() };
	return statics.GetForCurrentView();
}

AdvancedColorInfo Earendil::Windows::GetAdvancedColorInfo()
{
	DisplayInformation di{ GetDisplayInformation() };

	// TODO : handle di.AdvancedColorInfoChanged
	return di.GetAdvancedColorInfo();
}