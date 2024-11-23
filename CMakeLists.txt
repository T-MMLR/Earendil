# CMakeList.txt : CMake project for EarendilV2, include source and define
# project specific logic here.
#

# See all CMake release notes here : https://cmake.org/cmake/help/latest/release/index.html
cmake_minimum_required (VERSION 3.13.0 FATAL_ERROR)
set(CMAKE_TOOLCHAIN_FILE "C:\\vcpkg\\scripts\\buildsystems\\vcpkg.cmake")
set(VCPKG_TARGET_TRIPLET "x64-windows" CACHE STRING "")
project ("EarendilV2")

include(Common.cmake)

# C++20 supported since 3.12
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED On)
set(CMAKE_CXX_EXTENSIONS Off)
set(CMAKE_EXPORT_COMPILE_COMMANDS $<IF:$<CONFIG:Debug>,On,Off>)

find_package(spdlog REQUIRED)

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
