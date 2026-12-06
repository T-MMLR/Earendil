include(GenerateExportHeader)

if (CMAKE_PROJECT_VERSION)
    set(EARENDIL_VERSION_NUMBER ${CMAKE_PROJECT_VERSION})
else(CMAKE_PROJECT_VERSION)
    set(EARENDIL_VERSION_NUMBER 1)
endif(CMAKE_PROJECT_VERSION)


if(CMAKE_SYSTEM MATCHES Windows)
   set(EARENDIL_PLATFORM_NAME "Windows")
   # Each variable needs to be set both in the parent scope and current one otherwise it wont't be visible in configure_file below
   set(EARENDIL_PLATFORM_NAME ${EARENDIL_PLATFORM_NAME} PARENT_SCOPE)
   set(EARENDIL_PLATFORM_WINDOWS ON)
   set(EARENDIL_PLATFORM_WINDOWS ${EARENDIL_PLATFORM_WINDOWS} PARENT_SCOPE)
   message("Detected platform Windows")
elseif(CMAKE_HOST_SYSTEM MATCHES Linux)
   set(EARENDIL_PLATFORM_NAME "Linux")
   set(EARENDIL_PLATFORM_NAME ${EARENDIL_PLATFORM_NAME} PARENT_SCOPE)
   set(EARENDIL_PLATFORM_LINUX ON)
   set(EARENDIL_PLATFORM_LINUX ${EARENDIL_PLATFORM_LINUX} PARENT_SCOPE)
   message("Detected platform Linux")
elseif(CMAKE_HOST_SYSTEM MATCHES Darwin)
   set(EARENDIL_PLATFORM_NAME "MacOS")
   set(EARENDIL_PLATFORM_NAME ${EARENDIL_PLATFORM_NAME} PARENT_SCOPE)
   set(EARENDIL_PLATFORM_MAC_OS ON)
   set(EARENDIL_PLATFORM_MAC_OS ${EARENDIL_PLATFORM_MAC_OS} PARENT_SCOPE)
   message("Detected platform MacOS")
elseif(CMAKE_HOST_SYSTEM MATCHES Android)
   set(EARENDIL_PLATFORM_NAME "Android")
   set(EARENDIL_PLATFORM_NAME ${EARENDIL_PLATFORM_NAME} PARENT_SCOPE)
   set(EARENDIL_PLATFORM_ANDROID ON)
   set(EARENDIL_PLATFORM_ANDROID ${EARENDIL_PLATFORM_ANDROID} PARENT_SCOPE)
   message("Detected platform Android")
else(CMAKE_SYSTEM MATCHES Windows)
   set(EARENDIL_PLATFORM_NAME "Unknown")
   set(EARENDIL_PLATFORM_NAME ${EARENDIL_PLATFORM_NAME} PARENT_SCOPE)
   message("Unknown platform")
endif(CMAKE_SYSTEM MATCHES Windows)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(EARENDIL_DEBUG ON)
endif(CMAKE_BUILD_TYPE STREQUAL "Debug")


# @ONLY restricts variable replacement to variables with the format @VAR@ and not ${VAR}
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/GeneratedPlatformDefines.h.in" "${CMAKE_CURRENT_SOURCE_DIR}/include/common/GeneratedPlatformDefines.h" @ONLY)

add_library(Earendil SHARED 
    $<$<PLATFORM_ID:Windows>:
    platform_specific/Windows/src/plugin/PluginManager_Windows.cpp 
    platform_specific/Windows/src/app/Application_Windows.cpp
    platform_specific/Windows/src/common/Utils_Windows.cpp
    platform_specific/Windows/src/graphics/Color_Windows.cpp
    platform_specific/Windows/src/graphics/Window_Windows.cpp
    platform_specific/Windows/src/graphics/WindowService_Windows.cpp
    platform_specific/Windows/src/app/PlatformInfo_Windows.cpp
    >

    $<$<PLATFORM_ID:Linux>:
    platform_specific/Linux/src/plugin/PluginManager_Linux.cpp
    platform_specific/Linux/src/app/Application_Linux.cpp
    platform_specific/Linux/src/app/PlatformInfo_Linux.cpp
    >
    
    "include/plugin/CommonPlugin.h"
    "include/plugin/IPlugin.h"
    "src/plugin/IPlugin.cpp"
    "include/plugin/PluginManager.h"
    "src/plugin/PluginManager.cpp"
    "include/plugin/PluginDescriptor.h"
    "src/plugin/PluginDescriptor.cpp"
    "include/common/Result.h"
    "include/graphics/IGraphicsDevice.h"
    "src/graphics/IGraphicsDevice.cpp"
    "include/graphics/IGraphicsOutputDevice.h"
    "src/graphics/IGraphicsOutputDevice.cpp"
    "include/graphics/DisplayMode.h"
    "src/graphics/DisplayMode.cpp"
    "include/service/ServiceRegistry.h"
    "src/service/ServiceRegistry.cpp"
    "include/service/Service.h"
    "include/graphics/IGraphicsService.h"
    "include/common/Asserts.h"
    "include/app/ApplicationLoop.h"
    "include/app/IPlatformApplication.h"
    "include/app/CommandLine.h"
    "src/app/IPlatformApplication.cpp"
    "src/app/CommandLine.cpp"
    "src/app/ApplicationLoop.cpp"
    "include/common/Logger.h"
    "src/common/Logger.cpp"
    "include/graphics/GraphicsDeviceFeature.h"
    "src/graphics/GraphicsDeviceFeature.cpp"
    "include/graphics/IGraphicsLogicalDevice.h"
    "src/graphics/IGraphicsLogicalDevice.cpp"
    "include/graphics/ISwapChain.h"
    "include/graphics/ResourceFormat.h"
    "src/graphics/ResourceFormat.cpp"
    "src/graphics/IGraphicsService.cpp"
    "include/common/CommonMacros.h"
    "include/common/Bitflag.h"
    "include/graphics/IPlatformWindow.h"
    "include/graphics/ColorSpace.h"
    "include/graphics/IWindowService.h"
    "src/graphics/IWindowService.cpp"
    "include/app/PlatformInfo.h"
    "include/graphics/IGraphicsProfilingService.h"
    "include/graphics/GraphicsProfiler.h"
    "src/graphics/GraphicsProfiler.cpp"
    "include/service/LifetimeToken.h"
    "src/service/LifetimeToken.cpp"
    "include/service/SelfRegisteringService.h"
    "include/common/ScopedExitExecutor.h"
    "include/common/NonCopyable.h"
    "include/common/NonMovable.h"
    "include/common/Guid.h"
    "include/graphics/IDisplayManagementService.h"
    "src/graphics/IDisplayManagementService.cpp"
    "include/graphics/driver/IGraphicsDriverService.h"
    "include/graphics/display/EDID.h"
    "include/graphics/commands/ICommandList.h"
    "src/graphics/commands/ICommandList.cpp"
    "include/graphics/commands/ICommand.h"
    "include/graphics/commands/CommandCommon.h"
    "include/graphics/commands/types/CommandInsertDebugMarker.h"
    "include/common/Hash.h"
    "include/common/memory/Alignment.h"
    "include/graphics/resources/ResourceTypeRegistry.h"
    "src/graphics/resources/ResourceTypeRegistry.cpp"
    "src/graphics/resources/ResourceManager.cpp"
    "include/graphics/resources/private/IResourcePool.h"
    "include/graphics/resources/private/ResourcePool.h"
    "include/graphics/resources/types/Buffer.h"
    "src/graphics/resources/types/Buffer.cpp"
    "include/graphics/resources/types/Texture1D.h"
    "src/graphics/resources/types/Texture1D.cpp"
    "include/graphics/resources/types/Texture2D.h"
    "src/graphics/resources/types/Texture2D.cpp"
    "include/graphics/resources/ResourceCreationDesc.h"
    "src/graphics/resources/ResourceCreationDesc.cpp"
    "include/common/DebugName.h"
    "include/math/ScalarRange.h"
    "src/graphics/driver/IGraphicsDriverService.cpp"
    "include/graphics/commands/core/CommandProfilingEventMarker.h"
    "include/common/event/Event.h"
    "src/common/event/Event.cpp"
    "include/graphics/synchronization/Fence.h"
    "include/graphics/synchronization/SynchronizationCommon.h"
    "include/graphics/commands/types/CommandGPUSyncPoint.h"
    "include/graphics/commands/core/CommandResourceDependency.h"
    "include/common/memory/ArenaAllocator.h"
    "src/common/memory/ArenaAllocator.cpp"
    "include/graphics/commands/private/CommandRecorder.h"
    "src/graphics/commands/private/CommandRecorder.cpp")

generate_export_header(Earendil EXPORT_MACRO_NAME "EARENDIL_API" EXPORT_FILE_NAME "${CMAKE_CURRENT_SOURCE_DIR}/include/common/EarendilExport.h")

target_link_libraries(Earendil PUBLIC spdlog::spdlog)


if(${EARENDIL_PLATFORM_WINDOWS})
   # target_link_libraries appends and doesn't replace
   target_link_libraries(Earendil PRIVATE WindowsApp.lib)
endif(${EARENDIL_PLATFORM_WINDOWS})

if (MSVC)
    # The /SUBSYSTEM option has no impact on a library as it only defines the entry point of an executable
    # target_link_options(TestApp PRIVATE "/SUBSYSTEM:WINDOWS")
    target_sources(Earendil PRIVATE ../Earendil.natvis)
endif(MSVC)

include_directories(Earendil PRIVATE
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/core/include
        $<$<PLATFORM_ID:Windows>:${CMAKE_SOURCE_DIR}/core/platform_specific/Windows/include>
        $<$<PLATFORM_ID:Linux>:${CMAKE_SOURCE_DIR}/core/platform_specific/Linux/include>
    >
    $<INSTALL_INTERFACE:/include/${LIBRARY_NAME}>
)
include_directories(Earendil PUBLIC
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/core/include
        $<$<PLATFORM_ID:Windows>:${CMAKE_SOURCE_DIR}/core/platform_specific/Windows/include>
        $<$<PLATFORM_ID:Linux>:${CMAKE_SOURCE_DIR}/core/platform_specific/Linux/include>
    >
    $<INSTALL_INTERFACE:include>
)


install(TARGETS Earendil
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
