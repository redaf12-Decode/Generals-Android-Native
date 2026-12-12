# Android Port Completion Audit

Scope: target repository `redaf12-Decode/Generals-Android-Native`, branch `Android-Port-arm64`,
baseline `5f7b1b41507d0cb563331807b178131acc383346`. The reference repository
`redaf12-Decode/Generals-Android-Port` (branch `Afork`, baseline `7d65302bec4d117d486b923ec387afc657ecb7f1`)
was used read-only as an engineering reference for Android builds, dependencies, packaging,
DXVK and validation. This audit does not modify the reference.

All build/test steps that require the Android SDK/NDK, CMake or a device could not be executed in
this environment (no `cmake`, NDK, JDK or emulator available). Findings below are therefore a
source-level audit; execution results are recorded as NOT VERIFIED in the completion report.

## 1. Repository layout (target)

```
<root>
  CMakeLists.txt, CMakePresets.json, vcpkg.json, .gitmodules (GeneralsReplays)
  AI_POLICY.md, CONTRIBUTING.md, LICENSE.md, README.md, README_UPSTREAM.md,
  SECURITY.md, THIRD_PARTY_NOTICES.md, TESTING.md, stlport.diff
  cmake/                     - CMake modules (compilers, config-*, dx8, stlport, stb, zlib, ...)
  Core/                     - engine core (GameEngine, GameEngineDevice, Libraries, Tools)
  Dependencies/             - Bink, D3DX8Compat, DbgHelp, MaxSDK, Miles, miniaudio, Precompiled, Usp10, Utility
  Generals/  GeneralsMD/    - game code (GameEngine + GameLogic/Client/Display)
  resources/
  scripts/                  - build helpers (docker, compile-*, cpp refactor tools, bigtool)
  tools/                    - dxvk, gen_scorch, glb_to_w3d, w3dlib, release scripts
  docs/                     - ANDROID-LAUNCHER.md, ANDROID-PORT.md, ANDROID-VULKAN-RENDERER.md, PORT_NOTES.md
  android/                  - Gradle/AGP project (settings.gradle.kts, app/, cmake/android.toolchain.cmake)
```

## 2. Build system audit

* Root `CMakeLists.txt`: top-level project, policy settings, `cmake/config-vcpkg.cmake`,
  `cmake/compilers.cmake`, dependency subdirectories (`Dependencies/Precompiled`,
  `Dependencies/Utility`, `Dependencies/Bink`, `Dependencies/Miles`, DbgHelp/Usp10 on Windows only),
  `resources/`, `Core/`, and `Generals`/`GeneralsMD` behind `RTS_BUILD_GENERALS` / `RTS_BUILD_ZEROHOUR`.
* `CMakePresets.json`: presets `vc6*`, `default`, `default-vcpkg`, `win32*`, `win64*`, `unix`,
  `mingw-w64-*`. No Android preset exists (Android builds go through the Gradle
  `externalNativeBuild` with `android/cmake/android.toolchain.cmake`).
* `vcpkg.json`: `zlib`, `stb`; optional `ffmpeg` feature (video). Baseline pinned.
* `.gitmodules`: `GeneralsReplays` -> https://github.com/TheSuperHackers/GeneralsReplays.
* No Android toolchain is wired into the root CMakePresets; the Android NDK toolchain wrapper is
  `android/cmake/android.toolchain.cmake` and is invoked from the Gradle `externalNativeBuild`.

## 3. Android application audit

Files (all under `android/`):

* `settings.gradle.kts`, `build.gradle.kts` (AGP 8.7.3, Gradle wrapper), `gradle.properties`.
* `app/build.gradle.kts`: `compileSdk 35`, `targetSdk 35`, `minSdk 26`, NDK `27.2.12479018`,
  ABI filters `arm64-v8a`, `x86_64`; `externalNativeBuild.cmake` at `src/main/cpp/CMakeLists.txt`
  with CMake version `3.31.6`; passes `-DGENERALS_LINK_ENGINE=<generalsLinkEngine>` (default OFF).
* `app/src/main/AndroidManifest.xml`: package `com.generalsx.android`, permissions
  `MANAGE_EXTERNAL_STORAGE`, `READ_EXTERNAL_STORAGE`, `WRITE_EXTERNAL_STORAGE`; feature
  `android.hardware.vulkan` (`0x00400000`, required=false); touchscreen (required=false);
  activities `LauncherActivity` (MAIN/LAUNCHER), `MainActivity`, `GameActivity`, `GameFolderPickerActivity`.
* `app/src/debug/AndroidManifest.xml`: makes `.GameActivity` exported for the debug instrumentation.
* Java sources: `LauncherActivity`, `MainActivity`, `GameActivity`, `GameRenderer`, `NativePaths`,
  `VulkanProbe`, `VulkanProbeReport`, `VulkanDeviceInfo`, `AppStorage`, `StorageAccess`,
  `GameFolderPath`, `GameFolderStore`, `GameFolderValidator`, `GameFolderPickerActivity`, `LaunchArguments`.
* C++ sources: `engine_jni.cpp`, `game_jni.cpp`, `vulkan_probe.cpp`, `vulkan_renderer.{h,cpp}`,
  `vulkan_texture_pipeline.cpp`, `vulkan_scene_pipeline.cpp`, embedded SPIR-V headers
  (`vulkan_shaders.h`, `vulkan_scene_shaders.h`, `vulkan_scene_texture_shaders.h`),
  GLSL kept in `shaders/`, `third_party/{stb_image.h, font8x8_basic.h}`.

## 4. Engine link audit

`android/app/src/main/cpp/CMakeLists.txt`:

* `option(GENERALS_LINK_ENGINE "..." OFF)`; when `ON`, the `generalsx` shared library gets
  `-DGENERALS_LINK_ENGINE=1` and links `z_gameengine` + `z_ww3d2`.
* The engine sources are pulled in via `add_subdirectory(${ZH_ROOT} ...)`, which builds the
  `z_gameengine` static library from the `GeneralsMD/Code/GameEngine` source list.
* JNI bridge `engine_jni.cpp`:
  * `Java_com_generalsx_android_GameRenderer_nativeSetPaths` sets `ZH_GAME_DIR` / `ZH_USER_DATA_DIR`.
  * `Java_com_generalsx_android_GameRenderer_nativeSetArguments` rebuilds `__argc` / `__argv`.
  * `Java_com_generalsx_android_GameRenderer_nativeRunEngine` `chdir`s to the game path, checks for
    `INIZH.big` or `Data/INI/Default/GameData.ini`, then calls `GameMain()` only when
    `GENERALS_LINK_ENGINE` is defined; otherwise it logs a warning and returns `-1`
    ("Engine not linked; rebuild with -PgeneralsLinkEngine=ON").
* `game_jni.cpp` implements the Vulkan surface lifecycle (`nativeStart/Stop/Resize/Touch`),
  scene demo hooks, frame counting, and the `AndroidVulkan*` extern "C" hooks consumed by the
  engine's Android device layer (`AndroidGameEngine.cpp`). `AndroidInputPushTouch` is a real
  implementation when the engine is linked, otherwise an empty stub.

## 5. Android engine device layer audit

Engine sources compiled into `z_gameengine` (see `GeneralsMD/Code/GameEngine/CMakeLists.txt`):

* `Source/Common/System/AndroidGameEngine.cpp` - `VulkanDisplay : public Display`, `AndroidMouse`,
  `AndroidKeyboard`, `AndroidDrawText`, `AndroidDefaultWindowDraw`, `AndroidGameWindowManager`,
  `AndroidGameClient`, `CreateGameEngine()` returning `AndroidGameEngine`.
  * `VulkanDisplay::init()` reads the surface size via `AndroidVulkanDisplayGetSize`.
  * `VulkanDisplay::draw()` calls `AndroidVulkanDisplayFrame()`.
  * `VulkanDisplay::drawImage()` loads image data through the file system and decodes it with
    `stb_image` (implementation in `AndroidImageLoader.cpp`).
  * `AndroidGameEngine` overrides create `StdLocalFileSystem`/`StdBIGFileSystem`,
  `GameLogic`, `AndroidGameClient`, `ModuleFactory`, `ThingFactory`, `FunctionLexicon`,
  `AndroidFontLibrary`, `AndroidDisplayStringManager`, `AndroidKeyboard`, `AndroidMouse`.
  * Audio, radar, particles, terrain visual, video player and web browser creation return `nullptr`
    (not yet implemented).
* `Source/Common/System/AndroidInput.cpp` - thread-safe touch queue (`AndroidInputPushTouch`,
  `AndroidInputPopTouch`).
* `Source/Common/System/AndroidFont.cpp`, `AndroidFont.h` - bitmap font library and display string
  manager built on `font8x8_basic.h`.
* `Source/Common/System/AndroidImageLoader.cpp` - stb_image implementation for texture decoding.
* Link-surface stubs (compiled into `z_gameengine`, see section 7):
  * `Source/Common/System/AndroidEngineStubs.cpp`
  * `Source/Common/System/AndroidRuntimeStubs.cpp`
  * `Source/Common/System/AndroidStackStubs.cpp`
  * `Source/Common/System/RegistryAndroid.cpp`
* `GeneralsMD/Code/Libraries/Source/WWVegas/W3DStub.cpp` - placeholder that keeps the `z_ww3d2`
  link target alive.

## 6. Renderer audit

* Original engine rendering: `Core/Libraries/Source/WWVegas/WW3D2` (`dx8wrapper.cpp`,
  `Direct3DCreate8`, `IDirect3DDevice8`) plus `Dependencies/D3DX8Compat`. D3D8 headers are fetched
  on Windows by `cmake/dx8.cmake` (min-dx8-sdk); the Windows path translates D3D8 to DXVK
  3.1.1 at runtime.
* Windows DXVK path: `tools/dxvk/build-dxvk.ps1` (DXVK v3.1.1 + patch
  `tools/dxvk/0001-d3d8-allow-shader-model-2-and-3.patch`).
* Android vendored platform headers (declarations only, no implementations):
  * `Core/Libraries/Include/Platform/D3D9Posix.h`, `D3D9PosixMath.h`, `RenderTypes.h`,
  * `Core/Libraries/Include/Platform/PosixD3D9/d3d9.h`, `d3d9types.h`, `d3d9caps.h`
    (thin shims).
* Android Vulkan code (in `android/app/src/main/cpp`): a standalone Vulkan capability probe
  (`generalsx_vulkan` -> `libgeneralsx_vulkan.so`), and a native Vulkan renderer
  (`generalsx` -> `libgeneralsx.so`) with: instance + Android surface, physical device selection,
  swapchain, depth resources, render pass, command buffers, sync objects, 2D pipeline
  (fill rects, lines, open rects, textured quads), 3D scene pipelines (untextured + textured,
  scene meshes, scene test triangle, demo terrain texture with procedural checker), scene camera
  (look-at/perspective MVP push constants). Draw calls are drained per frame by the render loop.
* The "diagnostic scene" (28x28 sine terrain + 64x64 checker + test triangle) is a Vulkan demo,
  not engine game data.

## 7. Stub audit

Every stub found in the Android path:

| Stub | File | Purpose | Status |
| --- | --- | --- | --- |
| `MapObject` ctor/dtor/`setName`/`setThingTemplate`/`getThingTemplate`/`getWaypointID`/`getWaypointName` | `AndroidEngineStubs.cpp` | link surface for engine code that references these symbols | Stub (no-op) |
| `TextureFilterClass::TextureFilterModeString` / `getTextureFilterMode` | `AndroidEngineStubs.cpp` | same | Stub |
| `WW3D::SyncTime`, `WW3D::Get_Texture_Reduction` | `AndroidEngineStubs.cpp` | same | Stub |
| `CreateIMEManagerInterface`, `TheIMEManager` | `AndroidEngineStubs.cpp` | IME subsystem not ported | Stub (`nullptr`) |
| `ReloadAllTextures` | `AndroidEngineStubs.cpp` | texture reload not ported | No-op |
| `WebBrowser::findURL`, `makeNewURL`, `TheWebBrowser` | `AndroidEngineStubs.cpp` | web browser not ported | Stub (`nullptr`) |
| `MOTDSystem` | `AndroidEngineStubs.cpp` | message-of-the-day dispatch | No-op (`MSG_IGNORED`) |
| `doSkyBoxSet`, `oversizeTheTerrain` | `AndroidEngineStubs.cpp` | terrain/skybox helpers | No-op |
| `testMinimumRequirements` | `AndroidEngineStubs.cpp` | minimum requirements probe | Stub (`TRUE`) |
| `ApplicationHInstance`, `ApplicationHWnd`, `OSDisplaySetBusyState` | `AndroidRuntimeStubs.cpp` | Win32 handles | Stub |
| `FillStackAddresses`, `StackDumpFromAddresses` | `AndroidStackStubs.cpp` | stack dump (only when no RTS_DEBUG/IG_DEBUG_STACKTRACE) | No-op |
| `GetStringFromGeneralsRegistry`, `GetStringFromRegistry`, `GetUnsignedIntFromRegistry`, `GetRegistryLanguage`, `GetRegistryGameName`, `GetRegistryVersion`, `GetRegistryMapPackVersion` | `RegistryAndroid.cpp` | registry reads | Stub (defaults) |
| `z_ww3d2` placeholder | `W3DStub.cpp` | link target for non-renderer engine libs | Placeholder |

Additional deliberate no-op overrides in `AndroidGameEngine.cpp` (`VulkanDisplay`): `reset`,
`update`, `createVideoBuffer`, `setClipRegion`, `enableClipping`, `setTimeOfDay`,
`createLightPulse`, `drawScaledVideoBuffer`, `drawVideoBuffer`, `setShroudLevel`, `clearShroud`,
`setBorderShroudLevel`, `takeScreenShot`, `toggleMovieCapture`, `toggleLetterBox`,
`enableLetterBox`, `preloadModelAssets`, `preloadTextureAssets`, `getAverageFPS`,
`getCurrentFPS`, `getLastFrameDrawCalls`, and several `create*Factory` overrides returning
`nullptr` (audio manager, radar, particle system, video player, terrain visual, web browser).

## 8. Dependency audit

* Android framework: `libandroid.so` (surface, log), `liblog.so`; NDK runtime `libc++_shared`
  (`-DANDROID_STL=c++_shared`).
* Vulkan: system `libvulkan.so` (Vulkan 1.0+ driver required at runtime); headers 1.3.275.
* vcpkg: `zlib`, `stb` (baseline pinned in `vcpkg.json`). Fallbacks: `cmake/zlib.cmake`
  (FetchContent zlib 1.1.4) and `cmake/stb.cmake` (vcpkg `FindStb`, else FetchContent
  `TheSuperHackers/stb` @ `5c205738c191bcb0abc65c4febfa9bd25ff35234`).
* Bundled sources: `Dependencies/Bink` (Bink video; the loader looks for `binkw32.dll` at
  runtime and uses a neutral stub when it is absent), `Dependencies/Miles` + `MiniMiles`
  (Miles audio on 64-bit; on Android the Miles CMake links the miniaudio backends
  `aaudio`, `OpenSLES`, `log`), `Dependencies/miniaudio` (header-only), `Dependencies/D3DX8Compat`
  (D3D8 compat; Windows path), `Dependencies/DbgHelp` and `Dependencies/Usp10` (Windows only; stubbed
  on non-Windows in the root CMakeLists).
* Optional: the `ffmpeg` vcpkg feature (`vcpkg.json`, `cmake/config-vcpkg.cmake`,
  `RTS_BUILD_OPTION_FFMPEG`) for the FFmpeg video player.
* Not used on Android: D3D8/D3D9 implementation libraries, SDL3, DXVK (only the Windows DXVK
  build script exists; the Android DXVK build is part of the renderer architecture plan).

## 9. Missing / unresolved items (summary)

1. No Android-compatible DXVK build (the engine's D3D8 path has no Android provider).
2. No implementation of the D3D9-shaped POSIX device (`IDirect3DDevice9`, `Direct3DCreate9`);
   only the headers are vendored.
3. The engine's WW3D2/D3D8 draw path is not reachable on Android; the linked engine currently
   renders through the standalone Vulkan display hooks and the diagnostic Vulkan scene.
4. Many engine subsystems are stubbed (`nullptr` creation overrides, registry stubs, link-surface
   stubs listed in section 7).
5. `AndroidVulkanDisplayFrame()` was an empty hook; it now waits for the Vulkan renderer to reach
   device idle so engine frame draws land in a presented frame.
6. Headless mode is opt-in via the `-headless` command line argument
   (`parseHeadless` in `CommandLine.cpp`). `CreateGameEngine()` no longer forces
   `m_headless = TRUE`; it falls back to headless only when no Android Vulkan display
   is available (`AndroidVulkanDisplayIsReady()` is false).

## 10. Verification status

* Not executed here: any configure/build/run step. The CI workflow `.github/workflows/android.yml`
  (engine-enabled invocation) is the execution path; see `docs/ANDROID-PORT-VALIDATION.md`.
