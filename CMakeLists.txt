# CMakeList.txt : CMake project for EarendilV2, include source and define
# project specific logic here.
#

# See all CMake release notes here : https://cmake.org/cmake/help/latest/release/index.html
cmake_minimum_required (VERSION 3.20.0)
# MSVC runtime library flags are selected by an abstraction.
cmake_policy(SET CMP0091 NEW)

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

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    # A lot of the assertion codes relies on an ASSUME macro, Clang will warn about potential side effects even if some safe cases
    add_compile_options(-Wno-assume)
endif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")

# ---------- Setup Sanitizers ----------------------------------
option(EARENDIL_ENABLE_SANITIZERS "Enable Sanitizers in Debug builds" OFF)

if(EARENDIL_ENABLE_SANITIZERS)
    # LLVM provides several compilers : clang.exe (C/C++ compiler or clang++.exe) and clang-cl.exe which takes command line arguments like MSVC, usually through the MSVC frontend
    if(WIN32 AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        # Windows Clang/clang-cl ASan requires the release MSVC CRT.
        # In particular, /MDd is not supported with ASan.
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
        set(VCPKG_CRT_LINKAGE dynamic)
        # clang actual compiler, through MSVC frontend
        if (CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
            # clang-cl, disable assume warnings
            add_compile_options($<$<CONFIG:Debug>:/fsanitize=address> $<$<CONFIG:Debug>:/Zi>)
            # Can't enable $<$<CONFIG:Debug>:/fsanitize=address> because it gets interpreted as a filename to link against
            # add_link_options($<$<CONFIG:Debug>:LINKER:/INCREMENTAL:NO> $<$<CONFIG:Debug>:LINKER:/DEBUG>  <$<CONFIG:Debug>:LINKER:/INCLUDE:__asan_seh_interceptor> "$<$<CONFIG:Debug>:LINKER:/WHOLEARCHIVE:${CLANG_RUNTIME_DIR}/clang_rt.asan_dynamic_runtime_thunk-x86_64.lib>" $<$<CONFIG:Debug>:LINKER:/INFERASANLIBS:NO>)
            add_link_options(
                /INCREMENTAL:NO
                /DEBUG
                /INCLUDE:__asan_seh_interceptor
                "/WHOLEARCHIVE:${CLANG_RUNTIME_DIR}/clang_rt.asan_dynamic_runtime_thunk-x86_64.lib"
                /INFERASANLIBS:NO
               )

            # CMake uses lld-link (LLVM linker) directly with clang-cl.exe, bypassing the compiler driver's automatic ASan runtime selection.
            execute_process(COMMAND "${CMAKE_CXX_COMPILER}" --print-resource-dir OUTPUT_VARIABLE CLANG_RESOURCE_DIR OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
            message("Clang resource directory where ASan will be searched : ${CLANG_RESOURCE_DIR}")
            link_libraries("$<$<CONFIG:Debug>:${CLANG_RESOURCE_DIR}/lib/windows/clang_rt.asan_dynamic-x86_64.lib>" "$<$<CONFIG:Debug>:${CLANG_RESOURCE_DIR}/lib/windows/clang_rt.asan_dynamic_runtime_thunk-x86_64.lib>")
        else()
            # clang++ with GNU-style frontend
            add_compile_options($<$<CONFIG:Debug>:-fsanitize=address> $<$<CONFIG:Debug>:-fno-omit-frame-pointer>)
            add_link_options($<$<CONFIG:Debug>:-fsanitize=address>)
        endif()
    # MSCV compiler and frontend
    elseif(MSVC)
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
        add_compile_options($<$<CONFIG:Debug>:/fsanitize=address> $<$<CONFIG:Debug>:/Zi>)
        add_link_options($<$<CONFIG:Debug>:/fsanitize=address> $<$<CONFIG:Debug>:/INCREMENTAL:NO> $<$<CONFIG:Debug>:/DEBUG>)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        add_compile_options($<$<CONFIG:Debug>:-fsanitize=address,undefined> $<$<CONFIG:Debug>:-fno-omit-frame-pointer>)
        add_link_options($<$<CONFIG:Debug>:-fsanitize=address,undefined>)
    endif()
else(EARENDIL_ENABLE_SANITIZERS)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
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