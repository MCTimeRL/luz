# Native C++20 Luz Installer & Updater (Win32 + Direct2D 1.1 + WinHTTP + CNG SHA-256 + miniz).
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_definitions(UNICODE _UNICODE)

include(FetchContent)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(INSTALL_PROJECT OFF CACHE BOOL "" FORCE)
FetchContent_Declare(miniz
  GIT_REPOSITORY https://github.com/richgel999/miniz.git
  GIT_TAG 3.0.2)
FetchContent_MakeAvailable(miniz)
if(TARGET miniz)
  set_target_properties(miniz PROPERTIES MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Headless core engine (detection, dependency graph, HTTP download, SHA-256, ZIP extraction, game bridge, self-install).
add_library(luzinstaller_core STATIC
  core/detect.cpp
  core/deps.cpp
  core/download.cpp
  core/engine.cpp
  core/game_bridge.cpp
  core/self_install.cpp)
target_include_directories(luzinstaller_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(luzinstaller_core PUBLIC luzcore miniz winhttp bcrypt shell32 ole32 uuid)
target_compile_options(luzinstaller_core PRIVATE /W4 /utf-8)

# Shared Direct2D renderer (used by both LuzInstaller.exe and installershot.exe).
add_library(luzinstaller_ui STATIC ui/renderer.cpp)
target_include_directories(luzinstaller_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/luz/src)
target_link_libraries(luzinstaller_ui PUBLIC luzinstaller_core d2d1 dwrite)
target_compile_options(luzinstaller_ui PRIVATE /W4 /utf-8)

# Main GUI executable.
add_executable(LuzInstaller WIN32 main.cpp ui/app.cpp app.manifest)
target_link_libraries(LuzInstaller PRIVATE luzinstaller_ui d3d11 dxgi dwmapi)
target_compile_options(LuzInstaller PRIVATE /W4 /utf-8)

# Offline comprehensive unit + E2E test suite.
add_executable(installertest tests/installertest.cpp)
target_link_libraries(installertest PRIVATE luzinstaller_core)
target_compile_options(installertest PRIVATE /W4 /utf-8)

# Offscreen Direct2D screenshot renderer for visual verification (DE + EN + HookRestart modal).
add_executable(installershot tests/installershot.cpp)
target_link_libraries(installershot PRIVATE luzinstaller_ui d3d11 dxgi windowscodecs ole32)
target_compile_options(installershot PRIVATE /W4 /utf-8)
