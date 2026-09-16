#include "AMDGraphicsProfilingService.h"

#include <common/Logger.h> // LOG_ERROR_BREAK

#include <graphics/IGraphicsDevice.h> // IGraphicsDevice

#include "AMDUtils.h" // LOG_AMD

#include <common/Asserts.h> // ASSERT_N_EQUAL

using namespace Earendil::Graphics;

AMDGraphicsProfilingService::AMDGraphicsProfilingService(::AGSContext *Context) : Context{ Context }
{
	ASSERT_N_EQUAL(Context, nullptr);
}

void AMDGraphicsProfilingService::Initialize()
{
}

void AMDGraphicsProfilingService::Deinitialize()
{
}

void AMDGraphicsProfilingService::BeginCPUEvent(const std::string& EventName)
{
}

void AMDGraphicsProfilingService::EndCPUEvent(const std::string& EventName)
{
}

void AMDGraphicsProfilingService::BeginGPUEvent(ICommandList& CommandList, const std::string& EventName)
{
#if !defined (AGS_EXCLUDE_DIRECTX_12)
	if (::agsDriverExtensionsDX12_PushMarker(Context, static_cast<ID3D12GraphicsCommandList*>(nullptr), EventName.c_str()) != ::AGSReturnCode::AGS_SUCCESS)
	{
		LOG_ERROR_BREAK(Earendil::AMD::AMD_LOGGER, "Could not insert GPU event for AMD GPU. Event : '{}'.", EventName);
	}
#endif
}

void AMDGraphicsProfilingService::EndGPUEvent(ICommandList& CommandList, [[maybe_unused]] const std::string& EventName)
{
#if !defined (AGS_EXCLUDE_DIRECTX_12)
	if (::agsDriverExtensionsDX12_PopMarker(Context, static_cast<ID3D12GraphicsCommandList*>(nullptr)) != ::AGSReturnCode::AGS_SUCCESS)
	{
		LOG_ERROR_BREAK(Earendil::AMD::AMD_LOGGER, "Could not end GPU event for AMD GPU. Event : '{}'.", EventName);
	}
#endif
}

void AMDGraphicsProfilingService::SetCPUMarker(const std::string& MarkerName)
{
}

void AMDGraphicsProfilingService::SetGPUMarker(ICommandList& CommandList, const std::string& MarkerName)
{
	ASSERT_N_EQUAL(Context, nullptr);
#if !defined (AGS_EXCLUDE_DIRECTX_12)
	if (::agsDriverExtensionsDX12_SetMarker(Context, static_cast<ID3D12GraphicsCommandList*>(nullptr), MarkerName.c_str()) != ::AGSReturnCode::AGS_SUCCESS)
	{
		LOG_ERROR_BREAK(Earendil::AMD::AMD_LOGGER, "Could not insert GPU marker for AMD GPU.");
	}
#endif
}

const std::string& AMDGraphicsProfilingService::GetToolName() const
{
	return RGP_NAME;
}

void AMDGraphicsProfilingService::SetStatValue(const std::string &StatName, float Value)
{
}
