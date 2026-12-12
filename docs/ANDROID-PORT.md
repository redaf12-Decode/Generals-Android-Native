# Android port — architecture and phase plan

## Status

**Milestone 3: the game engine is linked into the APK as `libgeneralsx.so`.**

The `android/` project builds `libgeneralsx.so` with CMake/NDK for `arm64-v8a` and `x86_64`.
It contains the Zero Hour engine (`GameMain`, `CreateGameEngine`, the Android device layer) and
the Vulkan renderer. The launcher validates the player's installation, passes the game and user
folders plus the engine arguments, and starts `GameActivity` directly. The renderer creates a
`VkInstance`, `VkSurfaceKHR`, swapchain and depth buffer, and presents frames.

The remaining runtime dependency is the player's retail Zero Hour installation
(`INIZH.big`, base-game archives and `Data/INI/Default/GameData.ini`). The engine refuses to start
with a clear log message when neither `INIZH.big` nor a loose `Data/INI/Default/GameData.ini` is
present. `libgeneralsx_vulkan.so` remains as the standalone Vulkan probe.

**Milestone 2 (done): the engine's core libraries cross-compile for `arm64-v8a`.**
`core_wwmath`, `core_wwlib`, `core_wwdebug`, `core_wwsaveload` and `core_wwstub` build with the
NDK toolchain. `WWAudio` and `WWDownload` also build for `arm64-v8a`; `WWDownload`'s FTP
client is stubbed on POSIX. The D3D8 renderer still needs the Vulkan port.

## Target architecture

```
LauncherActivity (Java)
   |  validates INIZH.big, stores game/user folders
   v
GameActivity (Java)
   |  SurfaceView -> android.view.Surface
   v
JNI  libgeneralsx.so  (C++17/20, engine + Vulkan renderer)
   |-- GameMain / CreateGameEngine / Android device layer
   |-- Vulkan: instance -> surface -> swapchain -> present
   `-- assets from the user's installation (INIZH.big + Data)
   |
   v
libvulkan.so (Android loader)  ->  vendor Vulkan driver

libgeneralsx_vulkan.so is the standalone Vulkan probe used by MainActivity.
```

## Toolchain

| Component | Version | Notes |
| --- | --- | --- |
| Gradle | 8.9 | wrapper checksum pinned |
| Android Gradle Plugin | 8.7.3 | supports compileSdk 35 |
| JDK | 17+ | CI uses Temurin 21 |
| compileSdk / targetSdk | 35 | |
| minSdk | 26 | Vulkan 1.0 floor; Android 8.0 |
| NDK | 27.2.12479018 (r27c) | Vulkan headers 1.3.275 |
| CMake | 3.31.6 | SDK-provided, pinned by `build.gradle.kts` |
| ABIs | `arm64-v8a`, `x86_64` | `arm64-v8a` is the device target |

The engine toolchain wrapper is `android/cmake/android.toolchain.cmake`. It resolves the NDK from
`ANDROID_NDK_HOME`, `ANDROID_NDK_ROOT`, or the newest NDK under `ANDROID_HOME/ndk`, and defaults to
`ANDROID_ABI=arm64-v8a`, `ANDROID_PLATFORM=android-26`, `ANDROID_STL=c++_shared`.

```bash
export ANDROID_NDK_HOME="$ANDROID_SDK_ROOT/ndk/27.2.12479018"
cmake -S . -B build-android -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=android/cmake/android.toolchain.cmake \
  -DCMAKE_BUILD_TYPE=Release
```

## Verification

```bash
# Host unit tests (parser) + APK
scripts/android/build-apk.sh debug

# Confirm the APK carries the engine and that it needs libvulkan.so
unzip -l android/app/build/outputs/apk/debug/app-debug.apk | grep 'lib/arm64-v8a/libgeneralsx.so'
readelf -d android/app/build/intermediates/merged_native_libs/debug/mergeDebugNativeLibs/out/lib/arm64-v8a/libgeneralsx.so | grep NEEDED

# The same script leaves the stripped engine libraries in:
#   android/app/build/outputs/native/debug/arm64-v8a/libgeneralsx.so
#   android/app/build/outputs/native/debug/x86_64/libgeneralsx.so
```

On a device, the Vulkan probe reports `status: ok`, `surface: created`, and at least one device
with `logical device: created`. The instrumentation test `FirstFrameTest` proves that the renderer
presents a frame.

### Verified in this change

- `:app:testDebugUnitTest` — 6 tests, 0 failures.
- `:app:assembleDebug` — APK contains `lib/arm64-v8a/libgeneralsx_vulkan.so` and
  `lib/x86_64/libgeneralsx_vulkan.so`.
- `llvm-readelf -d` on the arm64 library reports `NEEDED libvulkan.so`, `NEEDED libandroid.so` and
  `NEEDED liblog.so`.
- `:app:lintDebug` — passes.
- `:app:assembleRelease` — produces an unsigned release APK (signing is phase 5).
- `android/cmake/android.toolchain.cmake` — configures and builds an AArch64 test library.

## Phase plan

### Phase 1 — Android project and Vulkan bootstrap (done)

- Gradle project, AGP, NDK, CMake, SDK packages pinned.
- JNI library linking `libvulkan.so`, `libandroid.so`, `liblog.so`.
- `VkInstance` -> `VkSurfaceKHR` -> physical-device enumeration -> `VkDevice`.
- Host unit tests for the probe report parser.
- CI workflow `.github/workflows/android.yml`.

### Phase 2 — Engine cross-compile (in progress)

Configure the existing CMake tree with the NDK toolchain wrapper. The core, non-renderer
libraries now compile for `arm64-v8a`:

```bash
cmake -S . -B build-android -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=android/cmake/android.toolchain.cmake \
  -DCMAKE_BUILD_TYPE=Release
ninja -C build-android core_wwmath core_wwlib core_wwdebug core_wwsaveload core_wwstub
```

Completed:

- MiniMiles: Win32 `CRITICAL_SECTION`/`CreateThread`/`Interlocked*`/`Sleep` replaced with
  `std::mutex`/`std::thread`/`__atomic_*`; `mss.h` uses fixed-width types and an empty
  `__stdcall` on non-x86.
- Removed the dead `osdep/osdep.h` includes under `_UNIX`.
- Guarded the D3D8-only `To_D3DMATRIX`/`To_D3DXMATRIX` helpers in WWMath with `_WIN32`.
- Made the WWLib and profiler precompiled headers platform-aware, and excluded the legacy
  Windows-only profiler from the Android link closure.
- Applied the reference GameSpy patches: `GSI_UNIX` instead of `_UNIX`, C-only `strlwr`
  declarations, and no `pthread_cancel` on bionic. PIC is enabled for the GameSpy targets.
- `WWAudio`: POSIX `std::thread`/`std::condition_variable` delayed-release layer, portable
  path handling, cross-platform `MMSLockClass`, and pointer-sized Miles user data.
- `WWDownload`: POSIX build with a stubbed `CDownload`/`Cftp` and registry; patch downloads
  are disabled on Android and the Windows FTP client is unchanged.

Remaining blockers:

- `WW3D2`/`z_ww3d2`: the D3D8 headers (`d3d8.h`, `d3d8types.h`) include `<windows.h>` and
  `<objbase.h>`; the renderer calls `Direct3DCreate8`. Android needs the reference's
  D3D9-shaped POSIX layer plus a native Vulkan backend (GLES is out of scope), or an
equivalent D3D8-to-Vulkan backend.
- `FindThreads` reports no separate `pthread` library; bionic has pthreads in libc, so check
  `CMAKE_HAVE_LIBC_PTHREAD` before depending on `Threads::Threads`.

### Phase 3 — Platform layer

- SDL3 for the window, input and audio (AAudio/OpenSL ES backends).
- `SDLActivity` (or a subclass) to load the engine and hand it the surface.
- Touch input mapping and the SDL3 game activity remain.
- Storage and launcher: implemented in `android/`; see `docs/ANDROID-LAUNCHER.md`.
  - `MANAGE_EXTERNAL_STORAGE` plus a real-path folder picker; the game folder is used in place.
  - separate app-scoped user folder
    (`Android/data/com.generalsx.android/files/Generals` by default) with `Save/`, `Replays/`,
    `ArchivedReplays/`, `Logs/` and a merged first-run `Options.ini`.
  - presets for resolution, audio, skip intro and language.
  - `ZH_GAME_DIR`, `ZH_USER_DATA_DIR`, `-root`, `-user`, `-xres`, `-yres`, `-quickstart`; the
    user folder becomes the engine's working directory.

### Phase 4 — Renderer (Vulkan only)

- The fork's `WW3D2` still compiles the D3D8 core. `d3d8.h` pulls in `<windows.h>` and
  `<objbase.h>`, and `dx8wrapper.cpp` calls `Direct3DCreate8`; neither exists on Android.
- The Android renderer is Vulkan-only. GLES, `gles_backend` and `ZH_RENDERER_GLES_ONLY` are
  out of scope; the build defines `ZH_RENDERER_VULKAN_ONLY=1` and
  `ANDROID_RENDERER_BACKEND=VULKAN`.
- Port the reference's `Platform/PosixD3D9` and Vulkan-only `PosixDevice/Render`
  (`posixd3d9`), or keep the D3D8 front end behind a `d3d8to9` proxy. The D3D9-shaped
  headers are vendored and syntax-checked for the NDK.
- See `docs/ANDROID-VULKAN-RENDERER.md` for the file map, options and phases.

### Phase 5 — Packaging

- Stage the engine `.so` files and user-supplied game data; no game assets are committed.
- Release signing, versioning, and a device test matrix.

## Constraints and notes

- **No game data in the repository.** The user must provide a legitimate Generals / Zero Hour
  installation.
- **NDK Clang defines `__linux__`.** Treat `__linux__` as "POSIX, maybe Android"; use `__ANDROID__`
  for Android-only paths.
- **Vulkan is required by the engine renderer.** The probe APK declares it `required=false`
  so it installs on devices without Vulkan and reports the real capability.
- **This repository is based on the x64 Vulkan fork of TheSuperHackers/GeneralsGameCode**, not on
  the `Generals-Reforged-Android` reference repository. The reference was used for Android/Gradle
  conventions (NDK toolchain wrapper, Vulkan probe shape, manifest features), not copied wholesale.
