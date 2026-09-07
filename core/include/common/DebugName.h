#pragma once

#ifndef EARENDIL_CORE_COMMON_DEBUG_NAME_H
#define EARENDIL_CORE_COMMON_DEBUG_NAME_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/EarendilExport.h> // EARENDIL_API

#include <string> // std::string
#include <string_view> // std::string_view

namespace Earendil
{
	// Vulkan : vkSetDebugUtilsObjectNameEXT
	// D3D12 : ID3D12Object::SetName
	// See : https://devblogs.microsoft.com/directx/d3d12-debug-object-auto-naming/ and D3D12Debug5::SetEnableAutoDebugName (only visible in DRED and Debug Layer messages)

	class DebugName
	{
	public:
		EARENDIL_API virtual void SetDebugName_Internal(std::string_view Name) {}

		EARENDIL_API void SetDebugName(std::string_view Name)
		{
#if defined(EARENDIL_DEBUG)
			ObjectDebugName = Name;
			SetDebugName_Internal(Name);
#endif
		}

		EARENDIL_API std::string_view GetDebugName() const
		{
#if defined(EARENDIL_DEBUG)
			return ObjectDebugName;
#else
			return {};
#endif
		}

	private:
#if defined(EARENDIL_DEBUG)
		std::string ObjectDebugName;
#endif
	};
}

#endif // EARENDIL_CORE_COMMON_DEBUG_NAME_H