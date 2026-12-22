cmake_minimum_required(VERSION 3.16)
project(ForgeEngine VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

option(FORGE_FETCH_RAYLIB "Download and build raylib if it is not installed" ON)
option(FORGE_BUILD_TESTS "Build the Forge test executables" ON)

# ---------------------------------------------------------------- raylib ----
# Preferred: the system/MSYS2 package (pacman -S mingw-w64-ucrt-x86_64-raylib).
find_package(raylib 5.0 QUIET)
if(NOT raylib_FOUND)
    if(NOT FORGE_FETCH_RAYLIB)
        message(FATAL_ERROR
            "raylib >= 5.0 was not found and FORGE_FETCH_RAYLIB is OFF.\n"
            "MSYS2 UCRT64: pacman -S mingw-w64-ucrt-x86_64-raylib\n"
            "or configure with -DFORGE_FETCH_RAYLIB=ON.")
    endif()
    message(STATUS "raylib not installed - fetching raylib 5.5 from GitHub")
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG        5.5
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(raylib)
endif()

# ------------------------------------------------------- warning settings ----
add_library(forge_warnings INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(forge_warnings INTERFACE -Wall -Wextra -Wpedantic)
endif()

# ----------------------------------------------------------- Engine core ----
add_library(ForgeCore STATIC
    Engine/Core/Log.cpp
    Engine/Core/Application.cpp
    Engine/Scene/Scene.cpp
    Engine/Assets/AssetType.cpp
    Engine/Rendering/SceneRenderer.cpp)
target_include_directories(ForgeCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ForgeCore PUBLIC raylib PRIVATE forge_warnings)

# ----------------------------------------------------------------- Editor ----
add_library(ForgeEditorLib STATIC
    Editor/EditorApplication.cpp
    Editor/EditorContext.cpp
    Editor/Docking/DockModel.cpp
    Editor/Docking/DockSpace.cpp
    Editor/UI/Ui.cpp
    Editor/Panels/Panel.cpp
    Editor/Panels/HierarchyPanel.cpp
    Editor/Panels/InspectorPanel.cpp
    Editor/Panels/ConsolePanel.cpp
    Editor/Panels/AssetBrowserPanel.cpp
    Editor/Viewport/EditorCamera.cpp
    Editor/Viewport/Gizmo.cpp
    Editor/Viewport/GizmoMath.cpp
    Editor/Viewport/ViewportPanel.cpp)
target_include_directories(ForgeEditorLib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ForgeEditorLib PUBLIC ForgeCore PRIVATE forge_warnings)

add_executable(ForgeEditor main.cpp)
target_link_libraries(ForgeEditor PRIVATE ForgeEditorLib forge_warnings)
if(MINGW)
    # Avoid needing the MinGW runtime DLLs next to the exe.
    target_link_options(ForgeEditor PRIVATE -static-libgcc -static-libstdc++)
endif()

# ------------------------------------------------------------------ Tests ----
if(FORGE_BUILD_TESTS)
    enable_testing()
    add_executable(ForgeTestLog Tests/test_log.cpp)
    target_link_libraries(ForgeTestLog PRIVATE ForgeCore forge_warnings)
    add_test(NAME Log COMMAND ForgeTestLog)
    add_executable(ForgeTestScene Tests/test_scene.cpp)
    target_link_libraries(ForgeTestScene PRIVATE ForgeCore forge_warnings)
    add_test(NAME Scene COMMAND ForgeTestScene)
    add_executable(ForgeTestDock Tests/test_dock.cpp)
    target_link_libraries(ForgeTestDock PRIVATE ForgeEditorLib forge_warnings)
    add_test(NAME Dock COMMAND ForgeTestDock)
    add_executable(ForgeTestGizmo Tests/test_gizmo.cpp)
    target_link_libraries(ForgeTestGizmo PRIVATE ForgeEditorLib forge_warnings)
    add_test(NAME Gizmo COMMAND ForgeTestGizmo)
endif()
