cmake_minimum_required(VERSION 3.21)
project(sh2vr LANGUAGES C CXX)   # C: the MCP Game Bridge (src/gamebridge/bridge.c)

# sh2vr.dll: our UEVR C++ plugin for Silent Hill 2 (2024). Started 2026-10-23 as the skeleton the Lua pack is
# ported into one module at a time (modding-notes/2026-10-23-cpp-rewrite-plan.md). Static runtime, like the
# other Visceral plugins, so the game folder needs no extra runtime files.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

file(GLOB SH2VR_SOURCES CONFIGURE_DEPENDS src/*.cpp)
# 2026-12-22 (SH2-105): the MCP Game Bridge's in-game half, an unchanged copy of mcp-game-bridge-cubed core/ (gamevalues.h)
add_library(sh2vr SHARED ${SH2VR_SOURCES} src/gamebridge/bridge.c)
set_source_files_properties(src/gamebridge/bridge.c PROPERTIES COMPILE_DEFINITIONS _CRT_SECURE_NO_WARNINGS COMPILE_OPTIONS "/W3")
target_include_directories(sh2vr PRIVATE include src)
target_compile_definitions(sh2vr PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN WINVER=0x0A00 _WIN32_WINNT=0x0A00)
# /W4 for our code; 4100 and 4189 come from UEVR's own Plugin.hpp (unused parameters in its empty callbacks)
target_compile_options(sh2vr PRIVATE /W4 /wd4100 /wd4189 /EHsc /MP /utf-8)
set_target_properties(sh2vr PROPERTIES OUTPUT_NAME "sh2vr" PREFIX "")
# /Brepro: the same source always builds the same bytes (no time stamp), so a hash proves which build is installed.
target_compile_options(sh2vr PRIVATE /Brepro)
target_link_options(sh2vr PRIVATE /Brepro)
# handpaste.cpp draws its own pass on the injector's command list and compiles its two small programs at run time
target_link_libraries(sh2vr PRIVATE d3d12 d3dcompiler psapi)   # psapi: the game bridge's "modules" answer
