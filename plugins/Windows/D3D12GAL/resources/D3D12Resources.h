#pragma once

#ifndef EARENDIL_PLUGINS_D3D12_GAL_RESOURCES_D3D12_RESOURCES_H
#define EARENDIL_PLUGINS_D3D12_GAL_RESOURCES_D3D12_RESOURCES_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG

#include <common/Guid.h> // Guid

#include <vector> // std::vector

namespace Earendil::D3D12GAL
{
	class D3D12GraphicsLogicalDevice;
}

namespace Earendil::D3D12GAL::Resources
{
	class D3D12Resources
	{
	public:
		D3D12Resources(D3D12GraphicsLogicalDevice& Owner);
		~D3D12Resources() noexcept;
		void RegisterD3D12Resources();

	private:
		void UnregisterD3D12Resources();

	private:
		D3D12GraphicsLogicalDevice& Owner;
		std::vector<Earendil::Guid> RegisteredTypes;
	};
}

#endif // EARENDIL_PLUGINS_D3D12_GAL_RESOURCES_D3D12_RESOURCES_H