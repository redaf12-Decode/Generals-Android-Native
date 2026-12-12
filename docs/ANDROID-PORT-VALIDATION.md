# Android port validation

Scope: target repository `redaf12-Decode/Generals-Android-Native`, branch `Android-Port-arm64`.
Reference: `redaf12-Decode/Generals-Android-Port` (branch `Afork`), read-only.

This document describes the validation pipeline and the per-feature test matrix. It distinguishes
static/build validation (CI, no device) from real-device gameplay validation (manual, requires
hardware and a legitimate game installation).

## 1. CI pipeline (upgraded `.github/workflows/android.yml`)

The workflow is engine-enabled: it configures the Android ARM64 toolchain, builds the real engine
targets, links the actual game engine into the APK, packages the complete application and
validates the ELF/APK contents.

Jobs:

1. `setup` - checkout, JDK (Temurin 21), ccache, Android SDK (platform-tools, platforms;android-35,
   build-tools;35.0.0, ndk;27.2.12479018, cmake;3.31.6).
2. `build-native` - configures the root CMake project with
   `android/cmake/android.toolchain.cmake` (NDK) and builds the engine targets:
   `core_wwmath`, `core_wwlib`, `core_wwdebug`, `core_wwsaveload`, `core_wwstub`,
   `z_gameengine`, `z_ww3d2`, `deps_bink`, `deps_miles`, `deps_d3dx8compat` (where applicable).
3. `build-apk` - runs `./gradlew --no-daemon :app:testDebugUnitTest :app:assembleDebug
   -PgeneralsLinkEngine=ON` from `android/`.
4. `validate-apk` - checks the APK contents and the native libraries:
   * `lib/arm64-v8a/libgeneralsx.so`, `lib/arm64-v8a/libgeneralsx_vulkan.so`,
     `lib/x86_64/libgeneralsx.so`, `lib/x86_64/libgeneralsx_vulkan.so`;
   * no game data archives (`INIZH.big`, `Textures.big`, `Terrain.big`) inside the APK;
   * ELF machine is `ARM aarch64` for `arm64-v8a` and `x86-64` for `x86_64`;
   * `DT_NEEDED` entries for `libvulkan.so`, `libandroid.so`, `liblog.so`, `libc++_shared.so`
     (where applicable);
   * JNI entry points present (`Java_com_generalsx_android_GameRenderer_native*`,
     `Java_com_generalsx_android_VulkanProbe_nativeProbe`).
5. `test` - host unit tests (`:app:testDebugUnitTest`: `LauncherLogicTest`,
   `VulkanProbeReportTest`) and, when an emulator is available, the instrumentation test
   `FirstFrameTest`.
6. `upload-artifacts` - uploads the APK, the engine `.so` files and the validation logs.

The current `.github/workflows/android.yml` is an earlier bootstrap-only version (probe-only APK,
no engine ELF/APK validation, no native engine target build). It is replaced by the pipeline above.

## 2. Unit tests (host, run in CI)

| Test | File | What it verifies | Status |
| --- | --- | --- | --- |
| Launcher logic | `android/app/src/test/java/com/generalsx/android/LauncherLogicTest.java` | game folder validation, path/argument resolution | NOT VERIFIED (not run in this environment) |
| Vulkan probe report parsing | `android/app/src/test/java/com/generalsx/android/VulkanProbeReportTest.java` | `key=value` probe report parsing | NOT VERIFIED (not run in this environment) |

## 3. Instrumentation tests (device/emulator only)

| Test | File | What it verifies | Status |
| --- | --- | --- | --- |
| First frame | `android/app/src/androidTest/java/com/generalsx/android/FirstFrameTest.java` | the native renderer presents a frame (frame counter > 0) | NOT VERIFIED (requires a Vulkan device/emulator) |

## 4. Feature test matrix

| Feature | Method | Status |
| --- | --- | --- |
| Vulkan diagnostic scene | instrumentation `FirstFrameTest` + `nativeSceneDemo` | NOT VERIFIED (build-level source only) |
| Actual engine initialization (`GameMain`/`CreateGameEngine`) | requires retail install (`INIZH.big` or `Data/INI/Default/GameData.ini`) and engine-linked build | NOT VERIFIED |
| First actual game-renderer frame (engine renderer) | device; engine-linked `libgeneralsx.so` frame path | NOT VERIFIED |
| Main menu using real game data | device; launcher with real install | NOT VERIFIED |
| Terrain and map rendering | device; real `Terrain.big`/`Textures.big` | NOT VERIFIED (only procedural diagnostic terrain exists) |
| Models and units | device; real model/terrain data | NOT VERIFIED |
| Input and CommandSet | device touches/mouse/keyboard; `-root`, `-user`, `-xres`, `-yres`, `-quickstart` arguments | NOT VERIFIED (touch queue exists; game input mapping unverified) |
| Audio (music, positional sound) | device; Miles/miniaudio backend | NOT VERIFIED (source linked; runtime unverified) |
| Save/load | device; user data folder | NOT VERIFIED |
| Pause/resume | device; `GameActivity` lifecycle | NOT VERIFIED (renderer is stopped on `onPause`; no resume path) |
| Surface recreation and orientation | device; `surfaceChanged` -> `nativeResize`, rotation | NOT VERIFIED |

## 5. Build validation checklist (static)

* `GENERALS_LINK_ENGINE=ON` is required for the engine-linked APK; the workflow passes
  `-PgeneralsLinkEngine=ON`. An engine-enabled build must not silently fall back to bootstrap
  mode: `engine_jni.cpp` logs a warning and returns `-1` when the engine is not linked, and
  `nativeRunEngine` refuses to start without `INIZH.big` or `Data/INI/Default/GameData.ini`.
* The APK must contain the engine library; the bootstrap-only APK (probe only) is not a pass
  condition.
* No copyrighted game archives (`INIZH.big`, `Textures.big`, `Terrain.big`, replays) are
  packaged.

## 6. Honest classification summary

* PASS (source/build level, as far as verifiable in this environment): repository layout,
  CMake wiring of the Android device layer, engine link option plumbing, JNI entry points,
  stub audit, dependency inventory, documentation deliverables.
* FAIL / NOT VERIFIED: any step that requires the Android SDK/NDK, a device, or the user's game
  installation. In particular: ARM64 compilation, APK packaging, ELF validation, engine
  initialization, real rendering, gameplay, audio, save/load, pause/resume and orientation.
