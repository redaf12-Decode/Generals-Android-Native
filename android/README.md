# GeneralsX Android bootstrap

This is milestone 1 of the Android port: a real Android app that links **libvulkan.so**, creates a
**VkInstance**, creates a **VkSurfaceKHR** on the app's `SurfaceView`, enumerates physical devices,
and creates a logical **VkDevice**. It does not start the game yet.

The screen shows the loader version, the surface state and, for every physical device, its name,
Vulkan API version, queue families, swapchain/surface support, surface formats and present modes.

## Quick start

Prerequisites: JDK 17+ (21 works), `unzip`, and network access.

```bash
# 1. Install the Android SDK, build-tools, NDK and CMake (once).
scripts/android/setup-sdk.sh

# 2. Export what the build needs (the script prints these lines too).
export ANDROID_SDK_ROOT="$HOME/Android/Sdk"
export ANDROID_HOME="$ANDROID_SDK_ROOT"
export ANDROID_NDK_HOME="$ANDROID_SDK_ROOT/ndk/27.2.12479018"

# 3. Build the debug APK and run the host unit tests.
scripts/android/build-apk.sh debug
```

The APK is written to `android/app/build/outputs/apk/debug/app-debug.apk`.

```bash
adb install -r android/app/build/outputs/apk/debug/app-debug.apk
adb shell am start -n com.generalsx.android/.MainActivity
```

## Pinned toolchain

| Component | Version |
| --- | --- |
| Android Gradle Plugin | 8.7.3 |
| Gradle | 8.9 |
| compileSdk / targetSdk | 35 |
| minSdk | 26 (Vulkan 1.0 floor) |
| NDK | 27.2.12479018 (r27c) |
| CMake | 3.22.1 (from the SDK) |
| ABI | `arm64-v8a` (device), `x86_64` (emulator) |

## Layout

```
android/
  app/src/main/cpp/            libgeneralsx_vulkan.so: JNI + Vulkan probe
  app/src/main/java/...        MainActivity, VulkanProbe, report parser
  app/src/test/java/...        host JVM tests for the report parser
  cmake/android.toolchain.cmake  NDK toolchain wrapper for the engine build (not used by Gradle)
```

## Next steps

See [docs/ANDROID-PORT.md](../docs/ANDROID-PORT.md) for the architecture and the phase plan
(engine cross-compile, renderer backend, SDL3, audio, input, storage).
