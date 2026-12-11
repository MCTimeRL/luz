cmake_minimum_required(VERSION 3.21)
project(Luz CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "Luz is x64 only")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")  # no VC++ redist needed

# The core: knows mods, files and settings, nothing about a hook or the game. Tested offline.
add_library(luzcore STATIC src/core/mods.cpp src/core/json.cpp src/core/manifest.cpp src/core/state.cpp)
target_include_directories(luzcore PUBLIC src)
target_compile_options(luzcore PRIVATE /W4 /utf-8)

# luzui: the Luz card's look and pieces (src/ui: renderer, neon signs, style, kit), shared by Luz and LuzMenu.
add_library(luzui STATIC src/ui/overlay.cpp src/ui/neon.cpp src/ui/kit.cpp src/ui/cardlock.cpp)
target_include_directories(luzui PUBLIC src)
target_link_libraries(luzui PUBLIC d3d11 dxgi d2d1 dwrite dcomp dxguid)
target_compile_options(luzui PRIVATE /W4 /utf-8)

# The in-game manager as a ViceHook plugin: Luz.asi. ViceHook's exports are looked up at run time
# (src/hosts/vicehook.h), so building needs no ViceHook SDK and newer exports stay optional.
# Luz draws with luzui: Direct2D on a DirectComposition swap chain, in a window over the game.
add_library(Luz SHARED src/plugin/main.cpp src/hosts/vicehook.cpp src/ui/screen.cpp)
target_link_libraries(Luz PRIVATE luzcore luzui)
set_target_properties(Luz PROPERTIES SUFFIX ".asi")
target_compile_options(Luz PRIVATE /W4 /utf-8)

# The trainer as a ViceHook plugin: LuzMenu.asi, drawn with luzui. Natives through ViceHook's natives.h with LuzMenu's
# own nativecaller.h (third_party/vicehook-sdk), on exports looked up at run time: no ViceHook.lib either.
add_library(menucard STATIC src/menu/menu.cpp)
target_link_libraries(menucard PUBLIC luzcore luzui)
target_compile_options(menucard PRIVATE /W4 /utf-8)
add_library(LuzMenu SHARED src/plugin/luzmenu.cpp src/hosts/vicehook.cpp src/menu/game.cpp)
target_include_directories(LuzMenu PRIVATE third_party/vicehook-sdk)
target_link_libraries(LuzMenu PRIVATE menucard)
set_target_properties(LuzMenu PROPERTIES SUFFIX ".asi")
target_compile_options(LuzMenu PRIVATE /W4 /utf-8 /bigobj)

# Offline tests: build/Release/coretest.exe
add_executable(coretest tests/coretest.cpp)
target_link_libraries(coretest PRIVATE luzcore)
target_compile_options(coretest PRIVATE /W4 /utf-8)

install(TARGETS Luz LuzMenu RUNTIME DESTINATION bin)
install(FILES README.md LICENSE DESTINATION .)
install(DIRECTORY manifests/ DESTINATION manifests)

# Renders the screen off screen into PNGs (tests/uishot.cpp): build/Release/uishot.exe <background.png> <out-prefix>
add_executable(uishot tests/uishot.cpp src/ui/screen.cpp)
target_link_libraries(uishot PRIVATE luzcore luzui windowscodecs ole32)
target_compile_options(uishot PRIVATE /W4 /utf-8)

# LuzMenu's card off screen, over a made-up game: build/Release/menushot.exe <background.png> <out-prefix> [de|en]
add_executable(menushot tests/menushot.cpp)
target_link_libraries(menushot PRIVATE menucard windowscodecs ole32)
target_compile_options(menushot PRIVATE /W4 /utf-8)
