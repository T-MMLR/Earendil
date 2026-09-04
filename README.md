![Badge](https://github.com/T-MMLR/Earendil/actions/workflows/cmake-multi-platform.yml/badge.svg)

This is the repository of Earendil : a modern cross-platform graphics library, built around a modular architecture, allowing any graphics API to be implemented as a backend.

Currently supporting :
- D3D12
- Windows
- Linux executable and plugin loading
- AMD AGS
- NVIDIA NVAPI & Aftermath
- Intel IGCL
- Windows Pix integration

Linux full support and Vulkan coming soon !

# Project structure :
- /out/ : output binaries and install logic, *ignored by .gitignore*
- /core/ : main library and core features
- /core/src/ : private header and cpp files
- /core/include/ : public headers to distribute for plugin makers
- /plugins/ : plugins root
- /plugins/<plugin name>/ : specific plugin root
- /apps/ : apps and testing code

# Requirements

**CMake (3.20.0 minimum)**

**vcpkg** (the dependencies are listed in the vcpkg.json manifest)

**C++23** (compiled on MSVC, GCC or Clang)

Backends : D3D12, Vulkan

Platforms : Windows 10 (and above), Linux

# Plugin system

Earendil is built around modularity : each feature is a *service* provided by a *plugin*.

A plugin is a dynamically loaded library (currently, only Windows and Linux support is planned, they both provide dynamic libraries : DLLs and DSO respectively).

*Note : monolithic (static) build is considered for the future.*

Plugins can be loaded on demand or automatically, and they can each list their dependencies.

To simplify coding, we don't support "externally distributed" plugins : everything must be compiled with the same compiler and build mode as lots of data breaks DLL boundary.

# Windows (Visual Studio) debug symbols

When debugging with Visual Studio, dependencies debug symbols might not be setup correctly :
- Enable Microsoft server symbol Tools > Options > Debugging > Symbol and check "Microsoft Server"
- Add vcpkg dependencies' debug symbols : in that same window, using the "+" button, add the location of the debug binaries. On my computer it is *Earendil\out\build\x64-debug\vcpkg_installed\x64-windows\debug\bin*
- Optionally, click on "Load Symbols"
- Click Ok and debug your project

This is also important for *D3D12Core.dll* and *d3d12SDKLayers.dll*, which get copied next to the executable, without their PDB.


# Resources

See : https://github.com/nuclex-shared/build-system/blob/b603ba603037d8156cab03a7b3202460abdf0680/cmake/cplusplus.cmake
See : https://developer.unigine.com/docs/latest/code/cpp/plugins/
See : https://github.com/n-c0d3r/NRE
See : https://harrylovescode.gitbooks.io/vulkan-api/content/chap04/chap04-windows.html (cool tutorial about creating windows in win32 and X server for Linux)
See : https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/tree/main
See : https://therealmjp.github.io/posts/ten-years-of-d3d12/
See : https://github.com/NVIDIA-RTX/NRI
See : https://www.intel.com/content/www/us/en/developer/articles/code-sample/sample-application-for-direct3d-12-flip-model-swap-chains.html
See : https://github.com/GameTechDev/DX12-Multi-Adapter/blob/master/DX12_MASample/Source/DXUtil.h
See : https://github.com/Agrael1/Wisdom/blob/master/src/include/wisdom/dx12/dx12_command_list.cpp
See : https://github.com/google/dawn/blob/main/src/dawn/native/ for wrapper API for graphics
See : https://github.com/HenriMichelon/vireo_rhi/blob/main/src/Vireo.ixx
See : https://github.com/GPUOpen-Drivers/pal/tree/dev/src/core
See : https://github.com/confettifx/the-forge
See : https://github.com/gopro/ngfx
See : https://media.contentapi.ea.com/content/dam/ea/seed/presentations/wihlidal-halcyonarchitecture-notes.pdf
^ EA SEED Halcyon architecture abstraction, must read
See : https://www.gijskaerts.com/wordpress/?p=112
See : https://gpuopen.com/learn/understanding-gpu-context-rolls/

See : https://zeux.io/2020/02/27/writing-an-efficient-vulkan-renderer/

See : https://dev.epicgames.com/community/learning/tutorials/DEwL/unreal-engine-a-frame-s-life

See : https://alextardif.com/RenderingAbstractionLayers.html

See : https://www.gijskaerts.com/wordpress/?p=112

TODO : Resizeable BAR memory
https://therealmjp.github.io/posts/gpu-memory-pool/
https://asawicki.info/news_1755_untangling_direct3d_12_memory_heap_types_and_pools
https://gpuopen.com/learn/get-the-most-out-of-smart-access-memory/

Integrate AMD AGS : https://gpuopen.com/amd-gpu-services-ags-library/
Integrate NVidia NVAPI : https://github.com/NVIDIA/nvapi/tree/main

Ideas for math library :
- Swizzle (with OpenGL style 0 swizzle)
- Builder pattern for transform matrices .translate(<...>).rotate(<...>)
- Literal operators for radians

GAL equivalent on Godot :
- 3.5 : [VisualServer](https://docs.godotengine.org/en/3.5/classes/class_visualserver.html)
- 4.0 : [RenderingServer](https://docs.godotengine.org/en/stable/classes/class_renderingserver.html)

See : https://github.com/FlaxEngine/FlaxEngine/blob/master/Source/Engine/GraphicsDevice/DirectX/DX12/GPUDeviceDX12.cpp

Integrate Khronos KTX texture format : https://github.com/KhronosGroup/KTX-Software

Shader compiler architecture :
- Each shader compiler is identified by a name, a platform support list, a graphics API, maybe a shader model
- They all register within a common service
- That service (broker) handles dispatching shader compilation requests to the appropriate shader compiler depending on the request's target platform, graphics API

See : https://github.com/FlaxEngine/FlaxEngine/blob/master/Source/Engine/ShadersCompilation/ShadersCompilation.cpp

---

# Plugins

## Windows

### D3D12 GAL (Graphics Abstraction Layer)
*Source code in plugins/Windows/D3D12GAL/*

The main plugin class is `D3D12GAL` (D3D12GAL.h and D3D12.cpp).
It is responsible for registering a new `IGraphicsService` implementation for D3D12, and correctly unloading it.


#### D3D12 Experimental Features

They are identified by a UUID and have to be individually enabled using `D3D12EnableExperimentalFeatures` from *d3d12.h*.

See : [https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-d3d12enableexperimentalfeatures](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-d3d12enableexperimentalfeatures)

This has to be called before ID3D12Device creation. Developer mode has to be enabled on the OS.

The list of D3D12 experimental features available is defined in *d3d12.h* :
- D3D12ExperimentalShaderModels
- D3D12TiledResourceTier4 (see : [https://microsoft.github.io/DirectX-Specs/d3d/D3D12TiledResourceTier4.html](https://microsoft.github.io/DirectX-Specs/d3d/D3D12TiledResourceTier4.html))
- D3D12MetaCommand (see : [https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nn-d3d12-id3d12metacommand](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nn-d3d12-id3d12metacommand))

See this list of NVidia D3D12 meta commands [https://gist.github.com/K0bin/09d02eaccc180296254621ecb7ab7db3](https://gist.github.com/K0bin/09d02eaccc180296254621ecb7ab7db3)
Use NVidia RTX MU library for raytracing acceleration structures memory management.

## Linux

### Vulkan GAL (Graphics Abstraction Layer)

Source : https://www.intel.cn/content/dam/develop/external/us/en/documents/api-without-secrets-introduction-to-vulkan-part-1-623619.pdf
https://www.intel.com/content/dam/develop/external/us/en/documents/api-without-secrets-introduction-to-vulkan-part-2-623623.pdf

# Enums

Usage like enum class ("scoped enum").

Compatible with switch statement (implicit conversion to integral type).

User readable string representation (at least conversion to straing, maybe parsing from string).

Easy conversion to underlying type.

Easy iteration over valid values (must work on non-sequential values and exclude special values like INVALID, MAX, NUM).
