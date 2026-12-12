# Android dependency matrix

Scope: target repository `redaf12-Decode/Generals-Android-Native`, branch `Android-Port-arm64`.
Reference: `redaf12-Decode/Generals-Android-Port` (branch `Afork`), read-only.

Legend: **APK** = packaged into the Android APK (as `lib/<abi>/...`); **Build** = required to
compile the native code on the host/CI; **Runtime** = required at app runtime on the device.

| Component | Version / source | ABIs | APK | Build | Runtime | Needed by | Notes |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Android NDK | r27c (`27.2.12479018`) | arm64-v8a, x86_64 | no | yes | - | all native builds | Pinned in `android/app/build.gradle.kts` (`ndkVersion`). |
| CMake (NDK integration) | 3.31.6 | host | no | yes | - | Gradle `externalNativeBuild` (`version = "3.31.6"`) | Pinned. |
| Gradle wrapper | 8.9 | host | no | yes | - | `android/gradlew` | checksum pinned. |
| Android Gradle Plugin | 8.7.3 | host | no | yes | - | `android/build.gradle.kts` | supports compileSdk 35. |
| JDK | 21 (CI), 17 (source/target compatibility) | host | no | yes | - | Gradle | Temurin in CI. |
| Android SDK platform | android-35 | host | no | yes | - | compileSdk 35 | installed by CI (`platforms;android-35`). |
| Android build tools | 35.0.0 | host | no | yes | - | - | installed by CI. |
| Vulkan headers | 1.3.275 (NDK) | host | no | yes | yes | `vulkan_renderer.*`, `vulkan_probe.cpp` | Renderer API version is 1.1; NDK headers are 1.3.275. |
| Vulkan runtime | Vulkan 1.0+ (driver) | device | no (system) | - | yes | `libvulkan.so` (system) | The app requires a Vulkan 1.0+ device; the probe reports capability. |
| `libandroid.so` | Android framework | device | no (system) | - | yes | `vulkan_renderer.cpp` (`ANativeWindow`), `vulkan_probe.cpp` | Surface/window. |
| `liblog.so` | Android framework | device | no (system) | - | yes | `engine_jni.cpp`, `game_jni.cpp` | `__android_log_print`. |
| `libc++_shared` | NDK STL | arm64-v8a, x86_64 | yes | yes | yes | engine C++17 | `-DANDROID_STL=c++_shared` is passed by Gradle. |
| Engine C++ runtime (`libc++`) | NDK | arm64-v8a, x86_64 | yes | yes | yes | `z_gameengine`, `z_ww3d2`, `generalsx` | NDK clang runtime. |
| zlib | 1.1.4 (`cmake/zlib.cmake` FetchContent) or 1.3.1 (vcpkg baseline `9e593bb18ea69cc5095e012465dcd675a822ed0d`) | arm64-v8a, x86_64 | no (static) | yes | yes (static) | `core_compression`, engine | Declared in `vcpkg.json`; also fetched by `cmake/zlib.cmake` for `core_compression`. |
| stb | git-tree pinned by vcpkg baseline (`TheSuperHackers/stb` @ `5c205738c191bcb0abc65c4febfa9bd25ff35234`) or vcpkg `FindStb` | arm64-v8a, x86_64 | no (header-only) | yes | yes (header-only) | image decoding/writing (`stb_image.h`, `stb_image_write_impl.cpp`) | Declared in `vcpkg.json`; `cmake/stb.cmake` prefers vcpkg, falls back to FetchContent. |
| Bink | vendored source (`Dependencies/Bink`) | arm64-v8a, x86_64 | yes (static) | yes | yes (static) | video playback (`BinkLoader`) | `BinkLoader` looks for `binkw32.dll` at runtime; a neutral stub is used when it is absent (so no Bink DLL is required). |
| Miles / MiniMiles | vendored source (`Dependencies/Miles`) | arm64-v8a, x86_64 | yes (static) | yes | yes (static) | audio | On 64-bit builds `MiniMiles.cpp` (miniaudio-based) is used; on Android the Miles CMake links `aaudio`, `OpenSLES`, `log` (miniaudio backends). |
| miniaudio | vendored header (`Dependencies/miniaudio`) | arm64-v8a, x86_64 | yes (header-only) | yes | yes (header-only) | audio (via MiniMiles) | Single-header implementation; no runtime `.so`. |
| OpenAL Soft | vcpkg (`openal-soft`, only in the `Afork` reference) | arm64-v8a, x86_64 | no | planned | yes | audio (positional sound) | Not used by the target branch; `Afork` pulls it via vcpkg. |
| D3DX8Compat | vendored source (`Dependencies/D3DX8Compat`) | arm64-v8a, x86_64 | yes (static) | yes | yes (static) | D3D8 compat helpers | Minimal reimplementation of the D3DX8 functions the game uses (64-bit builds). |
| DbgHelp | vendored source (`Dependencies/DbgHelp`) | arm64-v8a, x86_64 | no (Windows only) | yes | - | Windows only | Root CMake stubs the target on non-Windows (dummy INTERFACE lib). |
| Usp10 | vendored source (`Dependencies/Usp10`) | arm64-v8a, x86_64 | no (Windows only) | yes | - | Windows only | Root CMake stubs the target on non-Windows (dummy INTERFACE lib). |
| stlport | not vendored (VS6 only) | - | no | yes (dummy interface target) | - | VS6 only | Dummy `stlport` INTERFACE target on non-VS6. |
| ffmpeg | vcpkg feature `ffmpeg` (`vcpkg.json`, `cmake/config-vcpkg.cmake`, `RTS_BUILD_OPTION_FFMPEG`) | arm64-v8a, x86_64 | no (optional) | planned | yes (optional) | FFmpeg video player (`Core/GameEngineDevice/Source/VideoDevice/FFmpeg`) | Optional; replaces Bink for video. |
| SDL3 | not vendored on this branch | arm64-v8a, x86_64 | no | planned | planned | DXVK WSI (Option A in `docs/ANDROID-RENDERER-ARCHITECTURE.md`) | Comes from the `Afork` reference (SDL3 static + shader compile libs). |
| DXVK fork (`fbraz3/dxvk`) | not vendored on this branch | arm64-v8a, x86_64 | planned | planned | planned | D3D8 → DXVK path (Option A) | Version 2.6-based fork (commit `46a3bc01`), with `Patches/dxvk-android.patch`, `Patches/dxvk-android-force-opaque-alpha.patch`, `Patches/dxvk-android-missing-fallback-extensions.patch`, `Patches/dxvk-ios.patch`, `Patches/dxvk-vulkan11-adaptive.patch`, `Patches/dxvk-mali-g76-*`. |
| Engine libraries: `z_gameengine`, `z_ww3d2`, `core_ww*`, `deps_*` | in-tree sources | arm64-v8a, x86_64 | yes (static, merged into `libgeneralsx.so`) | yes | yes | engine + Android device layer | `z_ww3d2` is currently a placeholder on this branch. |
| App native library: `libgeneralsx.so` | built from `android/app/src/main/cpp` | arm64-v8a, x86_64 | yes | yes | yes | app JNI bridge + Vulkan renderer | Contains `engine_jni.cpp`, `game_jni.cpp`, `vulkan_renderer.cpp`, `vulkan_texture_pipeline.cpp`, `vulkan_scene_pipeline.cpp`. |
| Probe native library: `libgeneralsx_vulkan.so` | built from `vulkan_probe.cpp` | arm64-v8a, x86_64 | yes | yes | yes | Vulkan capability probe | Standalone probe library. |
| Game data (`INIZH.big`, `Textures.big`, `Terrain.big`, `Data/INI/Default/GameData.ini`, fonts, ...) | user-supplied | device/external storage | no | - | yes (read at runtime) | engine | Must not be packaged in the APK; accessed through the game folder path. |
| User data (`Android/data/com.generalsx.android/files/Generals`, `Save/`, `Replays/`, `ArchivedReplays/`, `Logs/`) | created by the app | device | no | - | yes | engine save/load, replay, log paths | Created by `AppStorage` / `GameFolderStore`. |

## Notes

* On this branch the engine consumes the vendored D3D9-shaped platform headers only
  (`Core/Libraries/Include/Platform/D3D9Posix.h`, `Core/Libraries/Include/Platform/PosixD9/d3d9.h` (shims));
  the D3D9 device implementation is not present. The D3D8 path is provided by the (planned) DXVK
  fork as described in `docs/ANDROID-RENDERER-ARCHITECTURE.md`.
* Nothing in this matrix has been executed; all versions are from the pinned configuration files.
