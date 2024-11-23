add_executable(TestApp "src/MainTestApp.cpp")
add_dependencies(TestApp Earendil)
target_link_libraries(TestApp Earendil)
target_include_directories(TestApp PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../../core/include")
if (MSVC)
    # The /SUBSYSTEM option has no impact on a library as it only defines the entry point of an executable
    # target_link_options(TestApp PRIVATE "/SUBSYSTEM:WINDOWS")
endif(MSVC)

set_target_properties(TestApp PROPERTIES
    INSTALL_RPATH ${CMAKE_INSTALL_PREFIX}/lib
    BUILD_WITH_INSTALL_RPATH ON
)