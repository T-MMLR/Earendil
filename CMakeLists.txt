# CMakeList.txt : CMake project for EarendilV2, include source and define
# project specific logic here.
#

# See all CMake release notes here : https://cmake.org/cmake/help/latest/release/index.html
cmake_minimum_required (VERSION 3.20.0)

project ("EarendilV2")

list(APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/")

# C++23 supported since 3.20
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED On)
set(CMAKE_CXX_EXTENSIONS Off)
set(CMAKE_EXPORT_COMPILE_COMMANDS $<IF:$<CONFIG:Debug>,On,Off>)

# Use manifest vcpkg.json
set(VCPKG_MANIFEST_MODE ON)

find_package(spdlog REQUIRED)
# Unfortunately, the vcpkg port of shader-slang doesn't provide the cmake config/modules for finding the library
# We need our own custom config file, which is created in the /cmake/ subdirectory
find_package(shader-slang CONFIG REQUIRED)

# ---------- Setup Sanitizers ----------------------------------
option(EARENDIL_ENABLE_SANITIZERS "Enable Sanitizers (ASAN, LSAN, UBSAN, MSAN) in Debug builds" ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

if (EARENDIL_ENABLE_SANITIZERS)
    if (MSVC)
        # MSVC doesn't support LeakSanitizer, UBSanitizer and MemorySanitizer
        # See : https://learn.microsoft.com/en-us/cpp/build/reference/fsanitize?view=msvc-170
        add_compile_options($<$<CONFIG:Debug>:/fsanitize=address> /Zi)
        add_link_options($<$<CONFIG:Debug>:/fsanitize=address> /INCREMENTAL:NO /DEBUG)
    elseif(CMAKE_HOST_SYSTEM MATCHES Darwin)
        # We are before the core/CMakeLists.txt has been executed, we can't use EARENDIL_PLATFORM_MAC_OS
        # clang doesn't support leak sanitizer on MacOS
        add_compile_options($<$<CONFIG:Debug>:-fsanitize=address,undefined>)
        add_link_options($<$<CONFIG:Debug>:-fsanitize=address,undefined>)
    else()
        # AddressSanitizer and MemorySanitizer can not be used together
        add_compile_options($<$<CONFIG:Debug>:-fsanitize=address,leak,undefined>)
        add_link_options($<$<CONFIG:Debug>:-fsanitize=address,leak,undefined>)
    endif(MSVC)
endif(EARENDIL_ENABLE_SANITIZERS)


# ---------- Setup output Directories -------------------------
if(NOT DEFINED CMAKE_LIBRARY_OUTPUT_DIRECTORY)
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY
    ${${PROJECT_NAME}_BINARY_DIR}/bin
    CACHE PATH
    "Single Directory for all Libraries"
    )
endif()

# --------- Setup the Executable output Directory -------------
if(NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY
    ${${PROJECT_NAME}_BINARY_DIR}/bin
    CACHE PATH
    "Single Directory for all Executables."
    )
endif()

# --------- Setup the Executable output Directory -------------
if(NOT DEFINED CMAKE_ARCHIVE_OUTPUT_DIRECTORY)
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY
    ${${PROJECT_NAME}_BINARY_DIR}/bin
    CACHE PATH
    "Single Directory for all static libraries."
    )
endif()


add_subdirectory("core")
add_subdirectory("plugins")
add_subdirectory("apps")