add_executable(TestApp WIN32 "src/ApplicationEntryPoint_Windows.cpp")
add_dependencies(TestApp Earendil)
target_link_libraries(TestApp Earendil)

get_target_property(EARENDIL_INCLUDES_FOR_TEST_APP Earendil INCLUDE_DIRECTORIES)

target_include_directories(TestApp PUBLIC "${EARENDIL_INCLUDES_FOR_TEST_APP}")

if (MSVC)
    # The /SUBSYSTEM option has no impact on a library as it only defines the entry point of an executable
    # target_link_options(TestApp PRIVATE "/SUBSYSTEM:WINDOWS")
endif(MSVC)

set_target_properties(TestApp PROPERTIES
    INSTALL_RPATH ${CMAKE_INSTALL_PREFIX}/lib
    BUILD_WITH_INSTALL_RPATH ON
)