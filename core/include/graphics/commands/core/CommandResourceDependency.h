#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_RESOURCE_DEPENDENCY_H
#define EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_RESOURCE_DEPENDENCY_H

#include <graphics/commands/ICommand.h>

namespace Earendil::Graphics::Commands::Core
{
	class alignas(COMMAND_ALIGNMENT) CommandResourceDependency final : public CommandPacketBase<ExecutionDomain::ALL, CommandTypeName("CommandResourceDependency")>
	{
	public:

	public:
		explicit inline CommandResourceDependency()
		{
		}
	};

	static_assert(CommandPacket<CommandResourceDependency>);
}

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_RESOURCE_DEPENDENCY_H