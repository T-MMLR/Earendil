![Badge](https://github.com/T-MMLR/Earendil/actions/workflows/cmake-multi-platform.yml/badge.svg)
*Note : I am out of Github Actions free plan execution time, meaning the CI jobs fail automatically*

This is the repository of Earendil : a modern cross-platform graphics library, built around a modular architecture, allowing any graphics API to be implemented as a backend.

Currently supporting :
- D3D12 and Agility SDK
- Windows (64 bits)
- HDR (the future renderer will follow HGIG recommendations)
- Linux (*W.I.P. : only base executable and plugin loading*)
- AMD AGS
- NVIDIA NVAPI & Aftermath
- Intel IGCL
- Windows Pix integration
- Deferred command lists for multithreaded recording (commands are first encoded as platform agnostic small payload POD in a buffer, then merged and translated)

Work in progress :
- Full Linux application support
- Vulkan


# Project structure :
- /out/ : output binaries and install logic, *ignored by .gitignore*
- /core/ : main library and core features
- /core/src/ : private header and cpp files
- /core/include/ : public headers to distribute for plugin makers
- /plugins/ : plugins root
- /plugins/<plugin name>/ : specific plugin source code
- /apps/ : apps and testing code

# Requirements

**CMake (3.20.0 minimum)**

**vcpkg** (the dependencies are listed in the vcpkg.json manifest)

**C++23** (compiled on MSVC, GCC or Clang)

Backends : D3D12, Vulkan (W.I.P.)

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
