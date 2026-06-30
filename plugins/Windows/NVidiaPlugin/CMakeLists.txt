include(FetchContent)

add_library(NVidiaPlugin SHARED 
    "NVidia.h"
    "NVidia.cpp"
    "NVidiaDisplayManagementService.h"
    "NVidiaDisplayManagementService.cpp"
    "NVAPIUtils.h"
    "NVAPIUtils.cpp")

# ------------------ NVAPI SDK ------------------

# Download NVAPI SDK, doesn't build anything
FetchContent_Declare(
    nvapi
    GIT_REPOSITORY https://github.com/NVIDIA/nvapi.git
    GIT_TAG main
)
FetchContent_MakeAvailable(nvapi)

message(STATUS "NVAPI SDK download source directory from git : ${nvapi_SOURCE_DIR}")

# Create an imported target
# https://cmake.org/cmake/help/latest/manual/cmake-buildsystem.7.html#imported-targets
# Pre-existing target for dependency
add_library(NVAPI::nvapi INTERFACE IMPORTED)

# The header files are right at the root of the repo
set_target_properties(NVAPI::nvapi PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${nvapi_SOURCE_DIR}"
)

# 64 bits or 32 bits static library
if (CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(NVAPI_LIB "${nvapi_SOURCE_DIR}/amd64/nvapi64.lib")
else()
    set(NVAPI_LIB "${nvapi_SOURCE_DIR}/x86/nvapi.lib")
endif()

set_target_properties(NVAPI::nvapi PROPERTIES
    INTERFACE_LINK_LIBRARIES "${NVAPI_LIB}"
)

# ------------------ NVAPI SDK ------------------

# NVAPI is only available on Windows, for x86 and x64 architectures

add_dependencies(NVidiaPlugin Earendil NVAPI::nvapi)


target_link_libraries(NVidiaPlugin PRIVATE Earendil NVAPI::nvapi)

get_target_property(EARENDIL_INCLUDES_FOR_NVidiaPlugin Earendil INCLUDE_DIRECTORIES)

target_include_directories(NVidiaPlugin PUBLIC "${EARENDIL_INCLUDES_FOR_NVidiaPlugin}")

# This is for static libraries and dynamic libraries (on most platforms)
set_target_properties(NVidiaPlugin PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/plugins/NVidiaPlugin")
set_target_properties(NVidiaPlugin PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}/plugins/NVidiaPlugin")
# Windows uses this for DLLs
set_target_properties(NVidiaPlugin PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/plugins/NVidiaPlugin")

# Unfortunately, vcpkg toolchain file injects extra steps and copies dependencies binaries to all runtime output directories.
# Here, because NVidiaPlugin depends on Earendil, which publicly links agains spdlog (and therefore fmt), two extra (non-plugin) DLLs will be copied to the /plugin/ directory.