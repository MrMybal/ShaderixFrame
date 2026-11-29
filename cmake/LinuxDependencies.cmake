# Native ELF renderer: DXVK Native (Vulkan) and native vkd3d-shader C API (HLSL).
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SF_SDL2 REQUIRED IMPORTED_TARGET sdl2)
pkg_check_modules(SF_GLIB REQUIRED IMPORTED_TARGET glib-2.0)
pkg_check_modules(SF_FFMPEG REQUIRED IMPORTED_TARGET libavformat libavcodec libavutil libswscale libswresample)
pkg_check_modules(SF_PANGO REQUIRED IMPORTED_TARGET pangocairo)
find_package(PNG REQUIRED)
find_library(SF_GIF_LIBRARY gif REQUIRED)
set(SF_LINUX_DEPS_ROOT "" CACHE PATH "Verified DXVK Native/vkd3d installation prefix")
find_path(SF_DXVK_INCLUDE dxvk/d3d11.h HINTS "${SF_LINUX_DEPS_ROOT}/usr/include" "${SF_LINUX_DEPS_ROOT}/include" REQUIRED)
find_library(SF_DXVK_D3D11 dxvk_d3d11 HINTS "${SF_LINUX_DEPS_ROOT}/usr/lib" "${SF_LINUX_DEPS_ROOT}/lib" REQUIRED)
find_library(SF_DXVK_DXGI dxvk_dxgi HINTS "${SF_LINUX_DEPS_ROOT}/usr/lib" "${SF_LINUX_DEPS_ROOT}/lib" REQUIRED)
find_library(SF_VKD3D_SHADER vkd3d-shader HINTS "${SF_LINUX_DEPS_ROOT}/lib" NO_DEFAULT_PATH REQUIRED)
# The host's Windows utility signatures are implemented by POSIX functions in this target.
include_directories(BEFORE "${SF_DXVK_INCLUDE}/dxvk")
include_directories(BEFORE "${SF_DXVK_INCLUDE}")
include_directories(BEFORE "${CMAKE_SOURCE_DIR}/src/platform/linux")
add_library(sf_linux_platform STATIC src/platform/linux/NativeOS.cpp src/platform/linux/HlslCompiler.cpp)
target_link_libraries(sf_linux_platform PUBLIC PkgConfig::SF_SDL2 PkgConfig::SF_GLIB PkgConfig::SF_FFMPEG PkgConfig::SF_PANGO PNG::PNG ${SF_GIF_LIBRARY} ${SF_DXVK_D3D11} ${SF_DXVK_DXGI} ${SF_VKD3D_SHADER} Threads::Threads ${CMAKE_DL_LIBS})
set(CMAKE_BUILD_RPATH "${SF_LINUX_DEPS_ROOT}/lib;${SF_LINUX_DEPS_ROOT}/usr/lib")
set(CMAKE_INSTALL_RPATH "$ORIGIN/lib")

add_compile_definitions(_stricmp=strcasecmp _strnicmp=strncasecmp)
add_compile_options("SHELL:-include strings.h")

# Direct includes within the pinned Shaderixel sources must see the same path adapter.
set_source_files_properties("${CMAKE_SOURCE_DIR}/vendor/shaderixel/src/core/Json.cpp" PROPERTIES COMPILE_OPTIONS "-include${CMAKE_SOURCE_DIR}/src/core/Common.h")

# Development DXVK libraries have sibling dependencies; keep build RPATH transitive.
add_link_options("LINKER:--disable-new-dtags")

target_include_directories(sf_linux_platform PRIVATE "${SF_LINUX_DEPS_ROOT}/include/vkd3d")
