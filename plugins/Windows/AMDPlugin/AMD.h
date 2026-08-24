#pragma once

#ifndef EARENDIL_PLUGINS_AMD_H
#define EARENDIL_PLUGINS_AMD_H

#include <plugin/IPlugin.h>

// Windows-specific headers and defines
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif // NOMINMAX

#include <windows.h> // For amd_ags.h

#include <amd_ags.h> // AGSContext


class AMD final : public Earendil::Plugin::IPlugin
{
public:
	~AMD() override = default;

	virtual void OnLoad() noexcept override;

	virtual void OnUnload() noexcept override;

private:
	::AGSContext *AGSContext{ nullptr };

public:
	static constexpr inline const char *const AMD_LOGGER{ "LogAMD" };
};

#endif // EARENDIL_PLUGINS_AMD_H