cmake_minimum_required(VERSION 3.21)
project(LuzHook CXX C)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "LuzHook is x64 only")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")  # no VC++ redist needed

include(FetchContent)
FetchContent_Declare(minhook
  GIT_REPOSITORY https://github.com/TsudaKageyu/minhook.git
  GIT_TAG v1.3.3)
FetchContent_GetProperties(minhook)
if(NOT minhook_POPULATED)
  FetchContent_Populate(minhook)  # v1.3.3 has no CMake build of its own
endif()
add_library(minhook STATIC
  ${minhook_SOURCE_DIR}/src/buffer.c ${minhook_SOURCE_DIR}/src/hook.c ${minhook_SOURCE_DIR}/src/trampoline.c
  ${minhook_SOURCE_DIR}/src/hde/hde64.c)
target_include_directories(minhook PUBLIC ${minhook_SOURCE_DIR}/include)

set(HOOK_SOURCES src/crash.cpp src/overlay.cpp src/console.cpp src/trace.cpp src/input.cpp src/spawn.cpp src/outfit.cpp src/flow.cpp src/patterns.cpp src/snap.cpp src/saves.cpp src/cash.cpp src/tracked.cpp src/text.cpp)

# The hook: LuzHook.dll in the layer's mods folder (+ LuzHook.lib, the import library plugins may link to).
# It loads the plugins in mods\Luz.
add_library(LuzHook SHARED src/core.cpp ${HOOK_SOURCES})
target_link_libraries(LuzHook PRIVATE minhook psapi)
target_compile_options(LuzHook PRIVATE /W4 /EHa)

# The Luz family's plugins: Luz.asi (mod manager, F3), LuzMenu.asi (trainer, F2), on luzcore and luzui (luz/).
add_subdirectory(luz)

# The native Luz Installer & Updater (LuzInstaller.exe, VODKA auto-detection, dependencies, in-game hot-reload).
add_subdirectory(installer)

# Release zip: mods\LuzHook.dll and mods\Luz\ (plugins, manifests), as they go into a layer's mods folder; SDK\.
install(TARGETS LuzHook RUNTIME DESTINATION mods ARCHIVE DESTINATION SDK/lib)
install(TARGETS Luz LuzMenu RUNTIME DESTINATION mods/Luz)
install(FILES brand/shots/ingame-2-park-car.jpg DESTINATION mods/Luz/previews RENAME park.jpg)
install(FILES luz/manifests/LuzHook.luz.json luz/manifests/LuzMenu.luz.json luz/manifests/worldsmith.luz.json
  DESTINATION mods/Luz)
install(DIRECTORY sdk/inc/ DESTINATION SDK/inc)
install(FILES README.md CHANGELOG.md LICENSE NOTICE.md tools/install.ps1 DESTINATION .)

# ---- Tests and dev tools (not shipped) ----------------------------------------------------------------------------

# Offline check against a game dump: build/Release/selftest.exe <game_scarlett_master.exe>
# (without an argument: the console's argument parser only)
add_executable(selftest tests/selftest.cpp ${HOOK_SOURCES})
target_link_libraries(selftest PRIVATE minhook psapi)
target_compile_options(selftest PRIVATE /EHa)

# Plugin loading and hot reload with a stand-in plugin: build/Release/reloadtest.exe build/Release/testplugin.asi
add_library(testplugin SHARED tests/testplugin.cpp)
set_target_properties(testplugin PROPERTIES SUFFIX ".asi")
add_executable(reloadtest tests/reloadtest.cpp ${HOOK_SOURCES})
target_link_libraries(reloadtest PRIVATE minhook psapi)
target_compile_options(reloadtest PRIVATE /EHa)

# Renders a sample draw list (rects, text, an image, notifications) to overlaytest.png
add_executable(overlaytest tests/overlaytest.cpp)
target_compile_options(overlaytest PRIVATE /EHa)

# Spawning experiments in game (docs/SPAWNING.md), dev mode: copy build/Release/SpawnLab.asi into mods\Luz, then reload
add_library(SpawnLab SHARED tests/spawnlab.cpp)
target_link_libraries(SpawnLab PRIVATE LuzHook)
set_target_properties(SpawnLab PROPERTIES SUFFIX ".asi")
