#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_RESOURCE_DEPENDENCY_H
#define EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_RESOURCE_DEPENDENCY_H

#include <graphics/commands/ICommand.h>

#include <common/Asserts.h> // ASSERT

#include <graphics/synchronization/SynchronizationCommon.h> // Dependency

namespace Earendil::Graphics::Commands::Core
{
	class alignas(COMMAND_ALIGNMENT) CommandResourceDependency final : public CommandPacketBase<ExecutionDomain::ALL, CommandTypeName("CommandResourceDependency")>
	{
	public:
		Dependency ResourceDependency;

	public:
		explicit inline CommandResourceDependency(const Dependency& ResourceDependency) : ResourceDependency{ ResourceDependency }
		{
			ASSERT(ResourceDependency.Resource.Resource.IsValid());
		}
	};

	static_assert(CommandPacket<CommandResourceDependency>);
}

#endif // EARENDIL_CORE_GRAPHICS_COMMANDS_TYPES_COMMAND_RESOURCE_DEPENDENCY_H