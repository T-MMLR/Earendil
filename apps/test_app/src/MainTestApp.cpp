#include <iostream>

#include <plugin/PluginManager.h>
#include <service/ServiceRegistry.h> // ServiceRegistry
#include <graphics/IGraphicsService.h> 
#include <graphics/IGraphicsOutputDevice.h> // IGraphicsOutputDevice
#include <common/Asserts.h>

int main(int argc, const char **argv)
{
	std::cout << "App Test started.\n";
	// std::shared_ptr<Earendil::Service::Service<Earendil::Graphics::IGraphicsService>> GraphicsService = std::make_shared<Earendil::Service::Service<Earendil::Graphics::IGraphicsService>>();
	// Earendil::Service::ServiceRegistry::GetInstance().RegisterService<Earendil::Graphics::IGraphicsService>(GraphicsService);
	Earendil::Plugin::PluginManager PluginManager;
	std::ignore = PluginManager.RegisterPluginByPath(".\\D3D12GAL");

	auto ptr = Earendil::Service::ServiceRegistry::GetInstance().GetService<Earendil::Graphics::IGraphicsService>();
	if (ptr)
	{
		Earendil::Graphics::IGraphicsService& GraphicsImplementation = ptr->GetImplementation();
		GraphicsImplementation.Initialize(true);
		std::cout << "Selected graphics service : " << GraphicsImplementation.GetAPIName() << "\n";
		for (size_t i{ 0 }; i < GraphicsImplementation.GetGraphicsDevicesCount(); i++)
		{
			std::cout << "Device " << i << " : " << GraphicsImplementation.GetGraphicsDeviceByIndex(i)->GetDeviceDescription() << "\n";
			size_t output_count{ GraphicsImplementation.GetGraphicsDeviceByIndex(i)->GetGraphicsOutputDevicesCount() };
			for (size_t j = 0; j < output_count; j++)
			{
				std::shared_ptr<Earendil::Graphics::IGraphicsOutputDevice> output = GraphicsImplementation.GetGraphicsDeviceByIndex(i)->GetGraphicsOutputDeviceByIndex(j);
				std::cout << "\t Output " << j << " : " << output->GetName() << " (Monitor : " << output->GetConnectedMonitor() << ")\n";
			}
		}

	}
	else
	{
		std::cerr << "Graphics service not found\n";
	}
}