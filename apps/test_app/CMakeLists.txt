if(EARENDIL_PLATFORM_WINDOWS)

    find_package(directx12-agility CONFIG REQUIRED)

endif(EARENDIL_PLATFORM_WINDOWS)

if(${EARENDIL_PLATFORM_WINDOWS})
   add_executable(TestApp WIN32 "src/ApplicationEntryPoint_Windows.cpp")
elseif(${EARENDIL_PLATFORM_LINUX})
   add_executable(TestApp "src/ApplicationEntryPoint_Linux.cpp")
endif(${EARENDIL_PLATFORM_WINDOWS})

add_dependencies(TestApp Earendil)
target_link_libraries(TestApp Earendil)

get_target_property(EARENDIL_INCLUDES_FOR_TEST_APP Earendil INCLUDE_DIRECTORIES)

target_include_directories(TestApp PUBLIC "${EARENDIL_INCLUDES_FOR_TEST_APP}")

if (MSVC)
    # The /SUBSYSTEM option has no impact on a library as it only defines the entry point of an executable
    # target_link_options(TestApp PRIVATE "/SUBSYSTEM:WINDOWS")
    # target_compile_options(TestApp PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
    # target_link_options(TestApp PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
else()
    target_compile_options(TestApp PRIVATE $<$<CONFIG:Debug>:-fsanitize=address>)
    target_link_options(TestApp PRIVATE $<$<CONFIG:Debug>:-fsanitize=address>)
endif(MSVC)

set_target_properties(TestApp PROPERTIES
    INSTALL_RPATH ${CMAKE_INSTALL_PREFIX}/lib
    BUILD_WITH_INSTALL_RPATH ON
)



if(EARENDIL_PLATFORM_WINDOWS)
    # If DX12-Agility target exists
    if(TARGET Microsoft::DirectX12-Agility)
        # make_directory is deprecated
        file(MAKE_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/D3D12/")
        add_custom_command(TARGET TestApp POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_PROPERTY:Microsoft::DirectX12-Core,IMPORTED_LOCATION_RELEASE> $<TARGET_FILE_DIR:TestApp>/D3D12
            COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_PROPERTY:Microsoft::DirectX12-Layers,IMPORTED_LOCATION_DEBUG> $<TARGET_FILE_DIR:TestApp>/D3D12
           COMMAND_EXPAND_LISTS
        )
    endif(TARGET Microsoft::DirectX12-Agility)

    add_dependencies(TestApp D3D12GAL)

    if (TARGET WinPix)
        add_dependencies(TestApp WinPix)

        # Installed through vcpkg
        find_package(winpixevent CONFIG REQUIRED)

        add_custom_command(TARGET TestApp POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:Microsoft::WinPixEventRuntime>
            $<TARGET_FILE_DIR:TestApp>
        )
    endif(TARGET WinPix)

    if(EARENDIL_ENABLE_SANITIZERS AND CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
        add_custom_command(TARGET TestApp
            POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CLANG_RESOURCE_DIR}/lib/windows/clang_rt.asan_dynamic-x86_64.dll"
            $<TARGET_FILE_DIR:TestApp>
            VERBATIM
        )
    endif()

endif(EARENDIL_PLATFORM_WINDOWS)


# Old, manual way :
# find_file(D3D12_CORE_LIBRARY "D3D12Core.dll")
# if(D3D12_CORE_LIBRARY)
#     add_custom_command(TARGET TestApp POST_BUILD
#         COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/D3D12/")
# 
#     # Copy found D3D12.dll to CMAKE_RUNTIME_OUTPUT_DIRECTORY/D3D12/
#     add_custom_command(TARGET TestApp POST_BUILD
#       COMMAND ${CMAKE_COMMAND} -E copy ${D3D12_CORE_LIBRARY} "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/D3D12/"
#       DEPENDS ${D3D12_CORE_LIBRARY}
#       COMMAND_EXPAND_LISTS
#       )
# endif(D3D12_CORE_LIBRARY)