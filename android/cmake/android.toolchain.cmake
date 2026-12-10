# Wrapper around the NDK's own CMake toolchain for the game engine build.
#
# Usage (from the repository root):
#   cmake -S . -B build-android -G Ninja \
#     -DCMAKE_TOOLCHAIN_FILE=android/cmake/android.toolchain.cmake \
#     -DCMAKE_BUILD_TYPE=Release
#
# ANDROID_NDK_HOME (or ANDROID_NDK_ROOT, or the newest NDK under ANDROID_HOME/ndk) must point at
# the NDK root. The Gradle app build does not use this file: AGP passes the NDK toolchain itself.

cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED ANDROID_NDK OR ANDROID_NDK STREQUAL "")
    if(DEFINED ENV{ANDROID_NDK_HOME})
        set(ANDROID_NDK "$ENV{ANDROID_NDK_HOME}")
    elseif(DEFINED ENV{ANDROID_NDK_ROOT})
        set(ANDROID_NDK "$ENV{ANDROID_NDK_ROOT}")
    elseif(DEFINED ENV{ANDROID_HOME})
        file(GLOB _zh_ndk_candidates LIST_DIRECTORIES true "$ENV{ANDROID_HOME}/ndk/*")
        if(_zh_ndk_candidates)
            list(SORT _zh_ndk_candidates)
            list(GET _zh_ndk_candidates -1 ANDROID_NDK)
        endif()
    endif()
endif()

if(NOT ANDROID_NDK OR NOT EXISTS "${ANDROID_NDK}/build/cmake/android.toolchain.cmake")
    message(FATAL_ERROR
        "Android NDK not found. Set ANDROID_NDK_HOME (or ANDROID_NDK_ROOT) to the NDK root, "
        "for example /opt/android-sdk/ndk/27.2.12479018.")
endif()

set(ANDROID_ABI "arm64-v8a" CACHE STRING "Android ABI (arm64-v8a is the supported device target)")
set(ANDROID_PLATFORM "android-26" CACHE STRING "Minimum Android API level")
set(ANDROID_STL "c++_shared" CACHE STRING "C++ standard library for the engine")

include("${ANDROID_NDK}/build/cmake/android.toolchain.cmake")
