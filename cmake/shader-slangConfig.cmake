# shader-slangConfig.cmake
find_path(SLANG_INCLUDE_DIR NAMES slang.h PATHS "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include")
find_library(SLANG_LIBRARY NAMES slang PATHS "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/lib")

add_library(slang INTERFACE)
target_include_directories(slang INTERFACE ${SLANG_INCLUDE_DIR})
target_link_libraries(slang INTERFACE ${SLANG_LIBRARY})


# Export target for find_package
set(shader-slang_FOUND TRUE)
