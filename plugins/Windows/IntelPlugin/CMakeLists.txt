include(FetchContent)

add_library(IntelPlugin SHARED 
    "Intel.h"
    "Intel.cpp"
    "IGCLUtils.h"
    "IGCLUtils.cpp"
    # "IntelDisplayManagementService.h"
    # "IntelDisplayManagementService.cpp"
    )

# ------------------ IGCL ------------------

# Download IGCL, doesn't build anything
FetchContent_Declare(
    igcl
    GIT_REPOSITORY https://github.com/intel/drivers.gpu.control-library
)
FetchContent_MakeAvailable(igcl)

message(STATUS "Intel IGCL download source directory from git : ${igcl_SOURCE_DIR}")

# Create an imported target
# https://cmake.org/cmake/help/latest/manual/cmake-buildsystem.7.html#imported-targets
# Pre-existing target for dependency
# This is a target created by FetchContent, that just contains the headers
add_library(IGCL::igcl INTERFACE IMPORTED)

# The header files are in the "include" subdirectory of the repo, specifying this avoid having to #include <include/igcl_api.h> and just use <igcl_api.h>
# It also prevents from directly including the content of the Samples or Source folder (example applications and C API wrapper, respectively)
set_target_properties(IGCL::igcl PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${igcl_SOURCE_DIR}/include"
)

# This is a STATIC library which just contains cApiWrapper.cpp (not mandatory but useful), which uses IGCL::igcl
# The plugin library will only link agains IGCLCWrapper
add_library(IGCLCWrapper STATIC "${igcl_SOURCE_DIR}/Source/cApiWrapper.cpp")
add_dependencies(IGCLCWrapper IGCL::igcl)
target_link_libraries(IGCLCWrapper PUBLIC IGCL::igcl)

# ------------------ IGCL ------------------

# IGCL is only available on Windows, for x86 and x64 architectures

add_dependencies(IntelPlugin Earendil IGCLCWrapper IGCL::igcl)


target_link_libraries(IntelPlugin PRIVATE Earendil IGCLCWrapper IGCL::igcl)

get_target_property(EARENDIL_INCLUDES_FOR_IntelPlugin Earendil INCLUDE_DIRECTORIES)

target_include_directories(IntelPlugin PUBLIC "${EARENDIL_INCLUDES_FOR_IntelPlugin}")

# This is for static libraries and dynamic libraries (on most platforms)
set_target_properties(IntelPlugin PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/plugins/IntelPlugin")
set_target_properties(IntelPlugin PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}/plugins/IntelPlugin")
# Windows uses this for DLLs
set_target_properties(IntelPlugin PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/plugins/IntelPlugin")

# Unfortunately, vcpkg toolchain file injects extra steps and copies dependencies binaries to all runtime output directories.
# Here, because IntelPlugin depends on Earendil, which publicly links agains spdlog (and therefore fmt), two extra (non-plugin) DLLs will be copied to the /plugin/ directory.