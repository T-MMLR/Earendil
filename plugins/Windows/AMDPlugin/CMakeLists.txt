include(FetchContent)

add_library(AMDPlugin SHARED 
    "AMD.h"
    "AMD.cpp"
    "AMDGraphicsDriverService.h"
    "AMDGraphicsDriverService.cpp"
    "AMDUtils.h"
    "AMDGraphicsProfilingService.h"
    "AMDGraphicsProfilingService.cpp"
    )

# ------------------ AMD AGS ------------------

# Download AGS, doesn't build anything
FetchContent_Declare(
    ags
    GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/AGS_SDK/
)
FetchContent_MakeAvailable(ags)

message(STATUS "AMD AGS download source directory from git : ${ags_SOURCE_DIR}")

# Create an imported target
# https://cmake.org/cmake/help/latest/manual/cmake-buildsystem.7.html#imported-targets
# Pre-existing target for dependency
# This is a target created by FetchContent, that just contains the headers
add_library(AGS::ags INTERFACE IMPORTED)

# The header files are in the "ags_lib/inc" subdirectory of the repo, specifying this avoid having to #include <ags_lib/inc/amd_ags.h> and just use <amd_ags.h>
# It also prevents from directly including the content of the samples folder
set_target_properties(AGS::ags PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${ags_SOURCE_DIR}/ags_lib/inc"
)

# 64 bits or 32 bits static library
if (CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(AGS_LIB "${ags_SOURCE_DIR}/ags_lib/lib/amd_ags_x64.lib")
    set(AGS_DLL "${ags_SOURCE_DIR}/ags_lib/lib/amd_ags_x64.dll")
else()
    set(AGS_LIB "${ags_SOURCE_DIR}/ags_lib/lib/amd_ags_x64.lib")
    set(AGS_DLL "${ags_SOURCE_DIR}/ags_lib/lib/amd_ags_x64.dll")
endif()

set_target_properties(AGS::ags PROPERTIES
    INTERFACE_LINK_LIBRARIES "${AGS_LIB}"
)

# ------------------ AMD AGS ------------------

# AGS is only available on Windows, for x86 and x64 architectures

add_dependencies(AMDPlugin Earendil AGS::ags)


target_link_libraries(AMDPlugin PRIVATE Earendil AGS::ags)

get_target_property(EARENDIL_INCLUDES_FOR_AMDPlugin Earendil INCLUDE_DIRECTORIES)

target_include_directories(AMDPlugin PUBLIC "${EARENDIL_INCLUDES_FOR_AMDPlugin}")

# This is for static libraries and dynamic libraries (on most platforms)
set_target_properties(AMDPlugin PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/plugins/AMDPlugin")
set_target_properties(AMDPlugin PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}/plugins/AMDPlugin")
# Windows uses this for DLLs
set_target_properties(AMDPlugin PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/plugins/AMDPlugin")

# Unfortunately, vcpkg toolchain file injects extra steps and copies dependencies binaries to all runtime output directories.
# Here, because AMDPlugin depends on Earendil, which publicly links agains spdlog (and therefore fmt), two extra (non-plugin) DLLs will be copied to the /plugin/ directory.

# Copy the AMD AGS DLL to the Earendil directory

add_custom_command(TARGET AMDPlugin POST_BUILD
           COMMAND ${CMAKE_COMMAND} -E copy_if_different
           ${AGS_DLL}
           ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
)