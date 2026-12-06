# Core commands

This subdirectory contains the declaration of "core" command types.

These are special commands that are used internally by the command list system. They are never exposed as commands that the library user can create and emplace manually.

They are usually created by specific methods, in order to be added at a specific point in the command stream, without explicitely explaining to the user how they are used.

They **must** be added to the `CORE_COMMANDS_IDS` array in graphics/commands/ICommandList.h.