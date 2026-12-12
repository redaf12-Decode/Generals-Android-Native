# GeneralsX Android launcher

This is the Android launcher and Vulkan bootstrap for GeneralsX.

- `LauncherActivity` asks for "All files access", browses real folders for the game installation,
  keeps a separate user-data folder, stores the presets, and starts the game.
- `MainActivity` receives the selected paths, forwards them to the native layer
  (`ZH_GAME_DIR`, `ZH_USER_DATA_DIR`), and runs the Vulkan probe.
- The game installation is used in place; nothing is copied into the app.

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
adb shell am start -n com.generalsx.android/.LauncherActivity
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
  app/src/main/cpp/            libgeneralsx_vulkan.so: JNI + Vulkan probe + path bridge
  app/src/main/java/...        LauncherActivity, MainActivity, folder picker, storage helpers
  app/src/main/res/layout/     launcher and game/probe screens
  app/src/test/java/...        host JVM tests for the launcher and report parser
  cmake/android.toolchain.cmake  NDK toolchain wrapper for the engine build (not used by Gradle)
```

## Storage

The launcher uses `MANAGE_EXTERNAL_STORAGE` (All files access) and a real-path folder browser.
The engine reads the selected installation directly and writes `Options.ini`, `Save/` and
`Replays/` to the app-scoped user folder
(`Android/data/com.generalsx.android/files/Generals` by default). The first-run `Options.ini` is
merged from the bundled `DefaultOptions.ini`, the installation's `DefaultOptions.ini` and the
launcher presets. See [docs/ANDROID-LAUNCHER.md](../docs/ANDROID-LAUNCHER.md).

## Next steps

See [docs/ANDROID-PORT.md](../docs/ANDROID-PORT.md) for the phase plan, and
[docs/ANDROID-VULKAN-RENDERER.md](../docs/ANDROID-VULKAN-RENDERER.md) for the Vulkan-only renderer.
