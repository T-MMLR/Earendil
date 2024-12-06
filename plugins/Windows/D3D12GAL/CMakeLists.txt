add_library(D3D12GAL SHARED "D3D12GAL.cpp" "D3D12GAL.h" "D3D12GALService.h" "D3D12GALService.cpp" "DXGI/DXGIGraphicsDevice.h" "DXGI/DXGIGraphicsDevice.cpp" "DXGI/DXGIVersion.h" "DXGI/DXGIOutputDevice.h" "DXGI/DXGIOutputDevice.cpp" "utils/WindowsUtils.h" "utils/WindowsUtils.cpp")
add_dependencies(D3D12GAL Earendil)

# Installed through vcpkg
find_package(directx-headers CONFIG REQUIRED)
target_link_libraries(D3D12GAL Earendil d3d12.lib dxgi.lib dxguid.lib Microsoft::DirectX-Headers Microsoft::DirectX-Guids)

get_target_property(EARENDIL_INCLUDES_FOR_D3D12GAL Earendil INCLUDE_DIRECTORIES)

# "${CMAKE_SOURCE_DIR}/core/include"
target_include_directories(D3D12GAL PUBLIC "${EARENDIL_INCLUDES_FOR_D3D12GAL}")