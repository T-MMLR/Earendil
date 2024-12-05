![Badge](https://github.com/T-MMLR/Earendil/actions/workflows/cmake-multi-platform.yml/badge.svg)

# Project structure :
- /out/ : output binaries and install logic, ignored by .gitignore
- /core/ : main application and core features
- /core/src/ : private header and cpp files
- /core/include/ : public headers to distribute for plugin makers
- /plugins/ : plugins root
- /plugin/<plugin name>/ : specific plugin root

See : https://github.com/nuclex-shared/build-system/blob/b603ba603037d8156cab03a7b3202460abdf0680/cmake/cplusplus.cmake
See : https://developer.unigine.com/docs/latest/code/cpp/plugins/
See : https://github.com/n-c0d3r/NRE
See : https://harrylovescode.gitbooks.io/vulkan-api/content/chap04/chap04-windows.html (cool tutorial about creating windows in win32 and X server for Linux)
Ideas for math library :
- Swizzle (with OpenGL style 0 swizzle)
- Builder pattern for transform matrices .translate(<...>).rotate(<...>)
- Literal operators for radians