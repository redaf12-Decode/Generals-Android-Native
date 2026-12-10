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

add_library(generalsx_game SHARED
    game_jni.cpp
    vulkan_renderer.cpp)

target_compile_features(generalsx_game PRIVATE cxx_std_17)
target_compile_definitions(generalsx_game PRIVATE VK_USE_PLATFORM_ANDROID_KHR=1)
target_include_directories(generalsx_game PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(generalsx_game PRIVATE -Wall -Wextra)
target_link_libraries(generalsx_game PRIVATE
    ${VULKAN_LIBRARY}
    ${ANDROID_LIBRARY}
    ${LOG_LIBRARY})
