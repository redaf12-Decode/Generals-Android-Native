cmake_minimum_required(VERSION 3.22)
project(generalsx_vulkan LANGUAGES CXX)

add_library(generalsx_vulkan SHARED vulkan_probe.cpp)

target_compile_features(generalsx_vulkan PRIVATE cxx_std_17)
target_compile_definitions(generalsx_vulkan PRIVATE VK_USE_PLATFORM_ANDROID_KHR=1)
target_compile_options(generalsx_vulkan PRIVATE -Wall -Wextra)

find_library(VULKAN_LIBRARY vulkan REQUIRED)
find_library(ANDROID_LIBRARY android REQUIRED)
find_library(LOG_LIBRARY log REQUIRED)

target_link_libraries(generalsx_vulkan PRIVATE
    ${VULKAN_LIBRARY}
    ${ANDROID_LIBRARY}
    ${LOG_LIBRARY})

set(ZH_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../..")
set(RTS_BUILD_GENERALS OFF CACHE BOOL "" FORCE)
set(RTS_BUILD_ZEROHOUR ON CACHE BOOL "" FORCE)
option(GENERALS_LINK_ENGINE "Link the game engine into the app (requires the Android device layer)" OFF)

# The D3D8 compatibility interface is Windows-only; the Android engine does not
# consume it, but the shared WWVegas target still names it.
if(NOT TARGET d3d8lib)
    add_library(d3d8lib INTERFACE)
endif()

add_subdirectory(${ZH_ROOT} ${CMAKE_CURRENT_BINARY_DIR}/generals_engine)

add_library(generalsx_game SHARED
    game_jni.cpp
    engine_jni.cpp
    vulkan_renderer.cpp
    vulkan_texture_pipeline.cpp
    vulkan_scene_pipeline.cpp)

target_compile_features(generalsx_game PRIVATE cxx_std_17)
target_compile_definitions(generalsx_game PRIVATE VK_USE_PLATFORM_ANDROID_KHR=1)
target_include_directories(generalsx_game PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(generalsx_game PRIVATE -Wall -Wextra)
target_link_libraries(generalsx_game PRIVATE
    ${VULKAN_LIBRARY}
    ${ANDROID_LIBRARY}
    ${LOG_LIBRARY})

if(GENERALS_LINK_ENGINE)
    target_compile_definitions(generalsx_game PRIVATE GENERALS_LINK_ENGINE=1)
    target_link_libraries(generalsx_game PRIVATE
        z_gameengine
        z_ww3d2)
endif()
