add_library(D3D12GAL SHARED 
	"D3D12GAL.cpp" 
	"D3D12GAL.h" 
	"D3D12GALService.h" 
	"D3D12GALService.cpp" 
	"DXGI/DXGIGraphicsDevice.h" 
	"DXGI/DXGIGraphicsDevice.cpp" 
	"DXGI/DXGIVersion.h" 
	"DXGI/DXGIOutputDevice.h" 
	"DXGI/DXGIOutputDevice.cpp"
	"DXGI/DXGIConstants.h"
	"D3D12GraphicsLogicalDevice.h"
	"D3D12GraphicsLogicalDevice.cpp"
	"D3D12Queue.h"
	"D3D12Queue.cpp"
	"DXGI/DXGIUtils.h"
	"DXGI/DXGIUtils.cpp"
	"DXGI/DXGISwapChain.h"
	"DXGI/DXGISwapChain.cpp"
	"D3D12Fence.h"
	"D3D12Fence.cpp"
	"Commands/D3D12CommandBufferAllocator.h"
	"Commands/D3D12CommandBufferAllocator.cpp" "resources/D3D12Resources.h" "resources/D3D12Resources.cpp")

add_dependencies(D3D12GAL Earendil)


# Installed through vcpkg
find_package(directx-headers CONFIG REQUIRED)
find_package(directx12-agility CONFIG REQUIRED)
# dwmapi.lib is necessary for dwmapi.h and DwmIsCompositionEnabled
target_link_libraries(D3D12GAL PRIVATE Earendil d3d12.lib dxgi.lib dxguid.lib dwmapi.lib Microsoft::DirectX-Headers Microsoft::DirectX-Guids Microsoft::DirectX12-Agility)

get_target_property(EARENDIL_INCLUDES_FOR_D3D12GAL Earendil INCLUDE_DIRECTORIES)

target_include_directories(D3D12GAL PUBLIC "${EARENDIL_INCLUDES_FOR_D3D12GAL}")

# This is for static libraries and dynamic libraries (on most platforms)
set_target_properties(D3D12GAL PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/plugins/D3D12GAL")
set_target_properties(D3D12GAL PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}/plugins/D3D12GAL")
# Windows uses this for DLLs
set_target_properties(D3D12GAL PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/plugins/D3D12GAL")

# Unfortunately, vcpkg toolchain file injects extra steps and copies dependencies binaries to all runtime output directories.
# Here, because D3D12GAl depends on Earendil, which publicly links agains spdlog (and therefore fmt), two extra (non-plugin) DLLs will be copied to the /plugin/ directory.