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
	"Commands/D3D12CommandBufferAllocator.cpp"
	"Commands/D3D12CommandList.h"
	"Commands/D3D12CommandList.cpp"
	"resources/D3D12ResourceTypes.h"
	"resources/D3D12ResourceTypes.cpp"
	"D3D12Utils.h"
	"Commands/D3D12CommandListManager.h"
	"Commands/D3D12CommandListManager.cpp")


# Installed through vcpkg
find_package(directx-headers CONFIG REQUIRED)
find_package(directx12-agility CONFIG REQUIRED)
find_package(D3D12MemoryAllocator CONFIG REQUIRED)

add_dependencies(D3D12GAL Earendil Microsoft::DirectX-Headers Microsoft::DirectX-Guids Microsoft::DirectX12-Agility GPUOpen::D3D12MemoryAllocator)

# dwmapi.lib is necessary for dwmapi.h and DwmIsCompositionEnabled
target_link_libraries(D3D12GAL PRIVATE Earendil d3d12.lib dxgi.lib dxguid.lib dwmapi.lib Microsoft::DirectX-Headers Microsoft::DirectX-Guids Microsoft::DirectX12-Agility GPUOpen::D3D12MemoryAllocator)

get_target_property(EARENDIL_INCLUDES_FOR_D3D12GAL Earendil INCLUDE_DIRECTORIES)

target_include_directories(D3D12GAL PUBLIC "${EARENDIL_INCLUDES_FOR_D3D12GAL}")

# This is for static libraries and dynamic libraries (on most platforms)
set_target_properties(D3D12GAL PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/plugins/D3D12GAL")
set_target_properties(D3D12GAL PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}/plugins/D3D12GAL")
# Windows uses this for DLLs
set_target_properties(D3D12GAL PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/plugins/D3D12GAL")

# Unfortunately, vcpkg toolchain file injects extra steps and copies dependencies binaries to all runtime output directories.
# Here, because D3D12GAl depends on Earendil, which publicly links agains spdlog (and therefore fmt), two extra (non-plugin) DLLs will be copied to the /plugin/ directory.

# Copy the D3D12MemoryAllocator DLL to the Earendil directory

add_custom_command(TARGET D3D12GAL POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<$<CONFIG:Debug>:$<TARGET_PROPERTY:GPUOpen::D3D12MemoryAllocator,IMPORTED_LOCATION_DEBUG>>
        $<$<CONFIG:Release>:$<TARGET_PROPERTY:GPUOpen::D3D12MemoryAllocator,IMPORTED_LOCATION_RELEASE>>
        $<$<CONFIG:RelWithDebInfo>:$<TARGET_PROPERTY:GPUOpen::D3D12MemoryAllocator,IMPORTED_LOCATION_RELEASE>>
        $<$<CONFIG:MinSizeRel>:$<TARGET_PROPERTY:GPUOpen::D3D12MemoryAllocator,IMPORTED_LOCATION_RELEASE>>
        ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
    COMMAND_EXPAND_LISTS
)