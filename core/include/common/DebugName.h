#pragma once

#ifndef EARENDIL_CORE_COMMON_DEBUG_NAME_H
#define EARENDIL_CORE_COMMON_DEBUG_NAME_H

#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG

#include <string> // std::string
#include <string_view> // std::string_view

namespace Earendil
{
	template<typename T>
	class DebugName
	{
	public:
		void SetDebugName(std::string_view Name)
		{
#if defined(EARENDIL_DEBUG)
			ObjectDebugName = Name;
			// TODO : call a service to handle setting the debug name
#endif
		}

		std::string_view GetDebugName() const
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