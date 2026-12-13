# The Luz family's plugins, built with LuzHook (../CMakeLists.txt adds this folder).
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_definitions(UNICODE _UNICODE)

# The core: knows mods, files, settings, catalog and updates, nothing about a hook or the game. Tested offline.
add_library(luzcore STATIC src/core/mods.cpp src/core/json.cpp src/core/manifest.cpp src/core/state.cpp src/core/catalog.cpp)
target_include_directories(luzcore PUBLIC src)
target_link_libraries(luzcore PUBLIC winhttp)
target_compile_options(luzcore PRIVATE /W4 /utf-8)

# luzui: the Luz card's look and pieces (src/ui: renderer, neon signs, style, kit), shared by Luz and LuzMenu.
add_library(luzui STATIC src/ui/overlay.cpp src/ui/neon.cpp src/ui/kit.cpp src/ui/cardlock.cpp src/ui/icons.cpp src/ui/visuals.cpp src/ui/glass.cpp src/ui/wordmark.cpp)
target_include_directories(luzui PUBLIC src)
target_link_libraries(luzui PUBLIC d3d11 dxgi d2d1 dwrite dcomp dxguid windowscodecs ole32 winmm dwmapi windowsapp CoreMessaging luzcore)
target_compile_options(luzui PRIVATE /W4 /utf-8)

# The in-game manager, a LuzHook plugin: mods\Luz\Luz.asi. LuzHook's exports are looked up at run time
# (src/hosts/luzhook.h): without LuzHook it stays loaded and does nothing.
# Luz draws with luzui: Direct2D on a DirectComposition swap chain, in a window over the game.
add_library(Luz SHARED src/plugin/main.cpp src/hosts/luzhook.cpp src/ui/screen.cpp)
target_link_libraries(Luz PRIVATE luzcore luzui shell32)
set_target_properties(Luz PROPERTIES SUFFIX ".asi")
target_compile_options(Luz PRIVATE /W4 /utf-8)

# The trainer, a LuzHook plugin: mods\Luz\LuzMenu.asi, drawn with luzui. Natives through LuzHook's sdk/inc/natives.h,
# bound at run time (LUZHOOK_RUNTIME: nativecaller.h calls through lh::g_native), so no LuzHook.lib either.
add_library(menucard STATIC src/menu/menu.cpp src/menu/hud.cpp)
target_link_libraries(menucard PUBLIC luzcore luzui)
target_include_directories(menucard PUBLIC ${PROJECT_SOURCE_DIR}/data)  # lists/: vehicles, looks, parts
target_compile_options(menucard PRIVATE /W4 /utf-8)
add_library(LuzMenu SHARED src/plugin/luzmenu.cpp src/hosts/luzhook.cpp src/menu/game.cpp)
target_include_directories(LuzMenu PRIVATE ${PROJECT_SOURCE_DIR}/sdk/inc ${PROJECT_SOURCE_DIR}/data)
target_compile_definitions(LuzMenu PRIVATE LUZHOOK_RUNTIME)
target_link_libraries(LuzMenu PRIVATE menucard)
set_target_properties(LuzMenu PROPERTIES SUFFIX ".asi")
target_compile_options(LuzMenu PRIVATE /W4 /utf-8 /bigobj)

# Offline tests: build/Release/coretest.exe
add_executable(coretest tests/coretest.cpp)
target_link_libraries(coretest PRIVATE luzcore)
target_compile_options(coretest PRIVATE /W4 /utf-8)


# Renders the screen off screen into PNGs (tests/uishot.cpp): build/Release/uishot.exe <background.png> <out-prefix>
add_executable(uishot tests/uishot.cpp src/ui/screen.cpp)
target_link_libraries(uishot PRIVATE luzcore luzui windowscodecs ole32 shell32)
target_compile_options(uishot PRIVATE /W4 /utf-8)

# LuzMenu's card off screen, over a made-up game: build/Release/menushot.exe <background.png> <out-prefix> [de|en]
add_executable(menushot tests/menushot.cpp)
target_link_libraries(menushot PRIVATE menucard windowscodecs ole32)
target_compile_options(menushot PRIVATE /W4 /utf-8)
