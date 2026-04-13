add_library(WinPix SHARED 
	"WinPix.cpp" 
	"WinPix.h" 
	"WinPixGraphicsProfilingService.h"
	"WinPixGraphicsProfilingService.cpp")

add_dependencies(WinPix Earendil)


# Installed through vcpkg
find_package(winpixevent CONFIG REQUIRED)

target_link_libraries(WinPix PRIVATE Earendil Microsoft::WinPixEventRuntime)

get_target_property(EARENDIL_INCLUDES_FOR_WinPix Earendil INCLUDE_DIRECTORIES)

target_include_directories(WinPix PUBLIC "${EARENDIL_INCLUDES_FOR_WinPix}")

# This is for static libraries and dynamic libraries (on most platforms)
set_target_properties(WinPix PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/plugins/WinPix")
set_target_properties(WinPix PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}/plugins/WinPix")
# Windows uses this for DLLs
set_target_properties(WinPix PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/plugins/WinPix")

# Unfortunately, vcpkg toolchain file injects extra steps and copies dependencies binaries to all runtime output directories.
# Here, because WinPix depends on Earendil, which publicly links agains spdlog (and therefore fmt), two extra (non-plugin) DLLs will be copied to the /plugin/ directory.