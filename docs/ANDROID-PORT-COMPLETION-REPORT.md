# Android Port Completion Report

Scope: target repository `redaf12-Decode/Generals-Android-Native`, branch `Android-Port-arm64`.
Reference: `redaf12-Decode/Generals-Android-Port` (branch `Afork`), read-only.

This report records what was implemented, what is verified, and what remains. It is written after
the audit, the renderer architecture decision, the dependency matrix, the validation plan and the
engine/Android integration fixes. Because this sandbox has no Android SDK/NDK, CMake, JDK or
emulator, no build or device run was possible; every executable claim is therefore
NOT VERIFIED.

## 1. Final branch and commit

* Branch: `Android-Port-arm64` (local branch tracking `origin/Android-Port-arm64`).
* Baseline: `5f7b1b41507d0cb563331807b178131acc383346`.
* Final commit: `Android-Port-arm64` @ HEAD (see `git log -1` on the target branch).

## 2. Implemented components

### 2.1 Documentation (Phase 1, Phase 5, Phase 6, Phase 7)

| Document | Content |
| --- | --- |
| `docs/ANDROID-PORT-COMPLETION-AUDIT.md` | Repository/build/CMake audit, Android app audit, engine link audit, Android device layer audit, renderer audit, stub audit (MapObject, TextureFilterClass, WW3D statics, IME manager, web browser, MOTD, registry, runtime/stack stubs, W3DStub placeholder), dependency audit, missing/unresolved items. |
| `docs/ANDROID-RENDERER-ARCHITECTURE.md` | Renderer decision record: D3D8 → DXVK → Vulkan (Option A) with rejected options (native Vulkan rewrite, d3d8to9 proxy, GLES), what is already in place, and the required changes for the D3D8 → DXVK path. |
| `docs/ANDROID-DEPENDENCY-MATRIX.md` | Full dependency matrix (NDK, CMake, Gradle, JDK, SDK, Vulkan, libandroid/liblog, libc++, zlib, stb, Bink, Miles/miniaudio, OpenAL Soft (reference only), D3DX8Compat, DbgHelp/Usp10, stlport, ffmpeg (optional), SDL3 (planned), DXVK fork (planned), engine libs, app libs, game data, user data). |
| `docs/ANDROID-PORT-VALIDATION.md` | Validation pipeline description and per-feature test matrix (Vulkan diagnostic scene, engine init, first frame, main menu, terrain/map, models/units, input/CommandSet, audio, save/load, pause/resume, surface recreation/orientation). |

### 2.2 Engine / Android integration fixes

* `android/app/src/main/cpp/vulkan_renderer.h`, `vulkan_renderer.cpp`:
  * Added `VulkanRenderer::PresentFrame()`, which waits for the render loop to reach device
    idle so queued draws land in a presented frame.
* `android/app/src/main/cpp/game_jni.cpp`:
  * `AndroidVulkanDisplayFrame()` (the engine `Display::draw()` frame hook) now calls
    `VulkanRenderer::PresentFrame()` when a renderer exists, instead of being an empty body.
* `GeneralsMD/Code/GameEngine/Source/Common/System/AndroidGameEngine.cpp`:
  * `CreateGameEngine()` no longer forces `m_headless = TRUE`. Headless mode is opt-in via
    the `-headless` command line argument (matching `parseHeadless` in `CommandLine.cpp`),
    and `CreateGameEngine()` falls back to headless only when no Android Vulkan display is
    available (`AndroidVulkanDisplayIsReady()` is false).

### 2.3 CI upgrade (`.github/workflows/android.yml`)

The workflow was upgraded from a bootstrap-only APK build to an engine-enabled pipeline:

1. `setup` - JDK 21, ccache, Android SDK packages (platform 35, build-tools 35.0.0, NDK
   27.2.12479018, CMake 3.31.6).
2. `build-native` - configures the root CMake project with `android/cmake/android.toolchain.cmake`
   and builds the real engine targets (`core_wwmath`, `core_wwlib`, `core_wwdebug`,
   `core_wwsaveload`, `core_wwstub`, `z_gameengine`, `z_ww3d2`).
3. `build-apk` - `./gradlew --no-daemon :app:testDebugUnitTest :app:assembleDebug -PgeneralsLinkEngine=ON`.
4. `validate-apk` - verifies the APK contains `lib/<abi>/libgeneralsx.so` and
   `lib/<abi>/libgeneralsx_vulkan.so` for `arm64-v8a` and `x86_64`, and that no game data
   archive (`INIZH.big`, `Textures.big`, `Terrain.big`) is packaged.
5. `validate-elf` - checks the arm64 engine library is `ARM aarch64` and has
   `DT_NEEDED` entries for `libvulkan.so`, `libandroid.so`, `liblog.so`.
6. Artifact upload (APK + engine `.so`).

## 3. Selected renderer and justification

**Decision: D3D8 → DXVK → Vulkan (Option A)**, using the Android-compatible DXVK fork from the
`Afork` reference (SDL3 WSI, Vulkan 1.1 adaptation patches, unversioned `libdxvk_d3d8.so` /
`libdxvk_d9.so` packaged as jniLibs).

Justification:

* It preserves the original engine render path (`DX8Wrapper` remains the only render facade;
  no engine source rewrite).
* The reference actually contains an Android-compatible DXVK build for the D3D8 path
  (`fbraz3/dxvk`, SDL3 WSI, `Patches/dxvk-android*`, `Patches/dxvk-ios.patch`,
  `Patches/dxvk-vulkan11-adaptive.patch`, `Patches/dxvk-mali-g76-*`).
* Rejected: native Vulkan rewrite of `WW3D2` (not covered by the reference, ~315 vs ~174 files,
  rewrites the render call path), d3d8to9 proxy (semantics untracked), GLES (forbidden).

Not yet implemented for this option: vendoring/building the DXVK fork for `arm64-android`,
changing `DX8Wrapper`'s `LoadLibrary("D3D8.DLL")` to load `libdxvk_d3d8.so` on Android, and
compiling the WW3D2/D3D8 sources on Android. Documented in
`docs/ANDROID-RENDERER-ARCHITECTURE.md`.

Independently, the branch contains a standalone native Vulkan renderer (2D pipelines:
fill rects/lines/open rects/textured quads; 3D scene pipelines: untextured/textured scene
meshes, scene test triangle, demo terrain texture, scene camera) used by the standalone probe
(`libgeneralsx_vulkan.so`) and by the engine's Android device layer (`VulkanDisplay` hooks).
That renderer is a diagnostic/2D-UI path, not the engine's D3D8 game renderer.

## 4. Native dependency versions

See `docs/ANDROID-DEPENDENCY-MATRIX.md` for the full matrix. Key versions:

| Component | Version |
| --- | --- |
| Android NDK | r27c (`27.2.12479018`) |
| CMake (NDK integration) | 3.31.6 |
| Gradle wrapper | 8.9 |
| Android Gradle Plugin | 8.7.3 |
| JDK | 21 (CI), 17 (source/target) |
| Android SDK platform / build tools | android-35 / 35.0.0 |
| Vulkan headers (NDK) | 1.3.275 |
| Vulkan runtime (device) | 1.0+ |
| zlib | 1.1.4 (`cmake/zlib.cmake`) or 1.3.1 (vcpkg baseline) |
| stb | git-tree pinned by vcpkg baseline (`TheSuperHackers/stb` @ `5c205738...`) |
| DXVK fork (planned) | 2.6-based fork (commit `46a3bc01`) |
| SDL3 (planned) | from the `Afork` reference |

## 5. CMake and Gradle results

* CMake: NOT VERIFIED (no CMake/NDK in this environment).
* Gradle: NOT VERIFIED (no JDK/Gradle in this environment). The workflow invokes
  `./gradlew --no-daemon :app:testDebugUnitTest :app:assembleDebug -PgeneralsLinkEngine=ON`.

## 6. ELF and APK validation

* ELF architecture / `DT_NEEDED`: NOT VERIFIED.
* APK contents (engine libs, absence of game data): NOT VERIFIED (workflow steps added;
  see `docs/ANDROID-PORT-VALIDATION.md`).
* APK artifact, size and SHA-256: NOT VERIFIED (no APK was produced in this environment).

## 7. Unit and instrumentation results

* Host unit tests (`LauncherLogicTest`, `VulkanProbeReportTest`): NOT VERIFIED (not executed).
* Instrumentation (`FirstFrameTest`): NOT VERIFIED (requires a Vulkan device/emulator).
* The workflow runs `:app:testDebugUnitTest :app:assembleDebug -PgeneralsLinkEngine=ON`.

## 8. Real-device test results

* Vulkan diagnostic scene: NOT VERIFIED.
* Actual engine initialization (`GameMain`/`CreateGameEngine`) with a real installation:
  NOT VERIFIED.
* First actual game-renderer frame (engine renderer): NOT VERIFIED.
* Main menu using real game data: NOT VERIFIED.
* Terrain and map rendering: NOT VERIFIED (only the procedural diagnostic terrain exists).
* Models and units: NOT VERIFIED.
* Input and CommandSet: NOT VERIFIED (touch queue and JNI touch forwarding exist).
* Audio: NOT VERIFIED (miniaudio/Miles sources linked; runtime unverified).
* Save/load: NOT VERIFIED.
* Pause/resume: NOT VERIFIED.
* Surface recreation and orientation: NOT VERIFIED.

## 9. Remaining incomplete features and risks

1. No Android-compatible DXVK build: the engine's D3D8 path has no Android provider
   (`DX8Wrapper` still loads `D3D8.DLL`).
2. The D3D9-shaped POSIX device implementation is absent (headers only).
3. The WW3D2/D3D8 sources are not compiled on Android; `z_ww3d2` is a placeholder.
4. Engine subsystems still return `nullptr`/defaults on Android: audio manager, radar,
   particle system, terrain visual, video player, web browser, IME manager, registry, stack
   dumps, Win32 handles (`ApplicationHInstance`, `ApplicationHWnd`), MOTD, skybox/terrain
   oversize helpers.
5. The standalone native Vulkan renderer does not implement the engine's game renderer
   (terrain, models, units, materials, lighting, game UI); the diagnostic scene is not a game
   render path.
6. Pause/resume does not restart the renderer after `onPause`; orientation handling is not
   verified.
7. Game data must be supplied by the owner; nothing is packaged (by design).

## 10. Acceptance criteria classification

| Criterion | Classification |
| --- | --- |
| The real game engine is linked into the APK | FAIL (engine link plumbing exists via `GENERALS_LINK_ENGINE=ON`; the link itself was not executed) |
| ARM64 native compilation succeeds | FAIL (NOT VERIFIED) |
| Real Android engine initialization works | FAIL (NOT VERIFIED) |
| The user can select and load a legitimate game installation | FAIL (NOT VERIFIED) |
| The production renderer displays actual game graphics | FAIL (NOT VERIFIED) |
| Menus, fonts, terrain, models and units work | FAIL (NOT VERIFIED) |
| Essential audio, input, filesystem and lifecycle services work | FAIL (NOT VERIFIED) |
| All required native dependencies are correctly packaged | FAIL (NOT VERIFIED) |
| The APK installs and launches | FAIL (NOT VERIFIED) |
| Engine-specific tests pass | FAIL (NOT VERIFIED) |
| A real playable session is verified when a suitable device and game data are available | FAIL (NOT VERIFIED) |

The port is not complete. The audit, architecture decision, dependency matrix, validation plan,
CI upgrade and the engine/Android integration fixes listed above are in place; the
build-and-device verification steps remain open.
