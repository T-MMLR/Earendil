#pragma once

#ifndef EARENDIL_PLUGINS_WIN_PIX_H
#define EARENDIL_PLUGINS_WIN_PIX_H

#include <plugin/IPlugin.h>

#include <memory> // std::shared_ptr

// See WinPixEventRuntime documentation : https://devblogs.microsoft.com/pix/winpixeventruntime/
// See this documentation on triggering captures programmatically : https://devblogs.microsoft.com/pix/programmatic-capture/
// See the pix3.h documentation : https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/tools/pix3/functions/pixbeginevent?view=gdk-2510
// We have to define
// #define USE_PIX 1
// Before including pix3.h
// In retail, use PIXBeginRetailEvent instead of PIXBeginEvent

namespace Earendil::Graphics
{
	class WinPixGraphicsProfilingService;
}

class WinPix final : public Earendil::Plugin::IPlugin
{
public:
	~WinPix() override = default;

	virtual void OnLoad() noexcept override;

	virtual void OnUnload() noexcept override;

private:
	// Earendil::Graphics::WinPixGraphicsProfilingService* ServiceInstance{ nullptr };
	std::shared_ptr<Earendil::Graphics::WinPixGraphicsProfilingService> ServiceInstance{ nullptr };

public:
	static constexpr inline const char* const WIN_PIX_LOGGER{ "LogWinPix" };
};

#endif // EARENDIL_PLUGINS_WIN_PIX_H