# Android renderer architecture decision

Scope: target repository `redaf12-Decode/Generals-Android-Native`, branch `Android-Port-arm64`.
Reference (read-only): `redaf12-Decode/Generals-Android-Port`, branch `Afork`.

## 1. Constraints

* The original engine renders through Direct3D 8: the engine calls
  `Direct3DCreate8` / `IDirect3DDevice8` (see `Core/Libraries/Source/WWVegas/WW3D2/dx8wrapper.cpp`,
  `dx8wrapper.h`). On Windows the engine hands D3D8 to DXVK 3.1.1 at runtime
  (`tools/dxvk/build-dxvk.ps1`, patch `tools/dxvk/0001-d3d8-allow-shader-model-2-and-3.patch`).
* The task forbids replacing the target engine with Reforged or another engine, forbids adding a
  GLES backend, and requires Vulkan as the target graphics API.
* No game assets may be committed; the user's retail installation supplies `INIZH.big`,
  `Textures.big`, `Terrain.big`, etc.
* The reference `Afork` is the only source that contains an Android-compatible DXVK build for the
  D3D8 path: it builds the `fbraz3/dxvk` fork (DXVK 2.6-based) for `arm64-android`, with the SDL3
  WSI (`Sdl3WsiDriver`), and applies ~29 patches (`Patches/dxvk-android*`, `dxvk-vulkan11-adaptive`,
  `dxvk-mali-g76-*`). It then loads the translation libraries from `libdxvk_d3d8.so` /
  `libdxvk_d3d9.so` (unversioned `.so` files, because Android's jniLibs packaging does not keep
  versioned symlinks).

## 2. Options considered

### Option A — D3D8 → DXVK → Vulkan (selected)

* Keep the original engine D3D8 code (`WW3D2`, `DX8Wrapper`, `IDirect3DDevice8`) unchanged.
* On Android, `DX8Wrapper`'s `LoadLibrary("D3D8.DLL")` must resolve to the Android DXVK
  translation library, i.e. `LoadLibrary("libdxvk_d3d8.so")`.
* The D3D8 entry point `Direct3DCreate8` is provided by the DXVK fork; the device interface is
  `IDirect3DDevice8` implemented over Vulkan.
* Vulkan is the backend; the SDL3 WSI is only used to present (via `libvulkan.so` + the Android
  window/surface).
* This is the same route the target already uses on Windows (patched DXVK 3.1.1), so it preserves
  engine semantics and shader/pixel-shader compatibility (the target carries a patch that allows
  shader model 2/3 for D3D8 devices; the Android fork needs the equivalent).

### Option B — Native Vulkan backend (rewrite of the D3D8 render layer)

* Port `WW3D2` to a D3D9/D3D11-shaped interface implemented on Vulkan (`PosixDevice/Render`,
  `posixd3d9`, SDL_GPU-style device, shader/pipeline caches).
* A description of this path exists in `docs/ANDROID-VULKAN-RENDERER.md` (files
  `PosixDirect3D9.cpp`, `PosixDevice9.cpp`, `SdlGpuFrame.cpp`, `SdlProgramCache.cpp`,
  `SdlResourceMirror.cpp`, `PosixResources9.cpp`, `GraphicsBackend.cpp`) and references the
  `Generals-Reforged-Android` repository, which is not part of the `Afork` reference.
* Rejected: it is a ~315-file merge against ~174 files in the target, it rewrites the render
  call path (risk of changing engine rendering behavior, which the task forbids), and it is not
  covered by any verified Android test in the reference.

### Option C — d3d8to9 proxy

* Map `Direct3DCreate8`/`IDirect3DDevice8` onto the reference's D3D9 device.
* Rejected: the reference removed its own d3d8to9 proxy when it moved `WW3D2` to D3D9; the
  semantic gaps are untracked and untestable here.

### Option D — GLES (d3d8gles)

* Present in the reference as a selectable backend, but the task explicitly forbids a GLES
  backend and requires Vulkan.

## 3. Decision

**Option A: D3D8 → DXVK → Vulkan**, using the Android-compatible DXVK fork from the `Afork`
reference (SDL3 WSI, Vulkan 1.1 adaptation patches, unversioned `libdxvk_d3d8.so`/`libdxvk_d3d9.so`
packaged as jniLibs).

Justification:

* Preserves the original engine, gameplay, simulation, AI and render call path
  (`DX8Wrapper` stays the only render facade; no engine source changes are required for the
  renderer itself).
* Uses an Android-compatible DXVK implementation that is actually verified in the reference
  (build scripts, patch list, APK packaging of unversioned DXVK `.so` files).
* Keeps Vulkan as the target graphics API.
* No GLES, no Reforged, no native Vulkan rewrite of `WW3D2`.

## 4. What is already in place on the target branch

* The engine `DX8Wrapper` still loads `D3D8.DLL` (Windows). The Android branch must load
  `libdxvk_d3d8.so` instead (see section 5).
* The target carries a Windows DXVK build script and the shader-model patch for the D3D8 path.
* The Android app already ships a standalone native Vulkan renderer (`android/app/src/main/cpp`:
  `vulkan_renderer.cpp`, `vulkan_texture_pipeline.cpp`, `vulkan_scene_pipeline.cpp`) used by the
  standalone Vulkan probe (`libgeneralsx_vulkan.so`) and by the engine's Android device layer
  (`AndroidGameEngine.cpp` `VulkanDisplay` hooks: fill rects, lines, open rects, images,
  scene meshes, textured scene draws, scene camera, frame hook).
* The engine's `Display` abstraction is implemented for Android by `VulkanDisplay`
  (`GeneralsMD/Code/GameEngine/Source/Common/System/AndroidGameEngine.cpp`), so the original
  engine UI/2D drawing path can run on top of the Vulkan renderer without touching game logic.
* The `AndroidVulkanDisplayFrame()` hook now waits for the Vulkan renderer to reach device idle
  (`VulkanRenderer::PresentFrame()`), so engine frame draws land in a presented frame.

## 5. Required changes for the D3D8 → DXVK path (not yet implemented)

1. Vendor the `fbraz3/dxvk` fork (or apply the reference patches) and build, for `arm64-android`
   and `x86_64`, the unversioned `libdxvk_d3d8.so` and `libdxvk_d3d9.so` libraries using the
   SDL3 WSI; apply `Patches/dxvk-android.patch`, `Patches/dxvk-ios.patch`,
   `Patches/dxvk-vulkan11-adaptive.patch` and the `dxvk-mali-g76-*` patch series.
2. Change the D3D8 library name in `DX8Wrapper::Reset` from `"D3D8.DLL"` to
   `"libdxvk_d3d8.so"` on Android (platform guard), so the existing `Direct3DCreate8` lookup
   keeps working.
3. Make the engine build link the WW3D2/D3D8 sources on Android (they currently are not compiled;
   `z_ww3d2` is a placeholder) and provide the D3D8 headers on Android (the reference takes the
   D3D8 headers from the DXVK checkout).
4. Package the DXVK libraries as jniLibs in the APK (unversioned `.so` names).
5. Remove/keep the standalone Vulkan diagnostic renderer and the `VulkanDisplay` Android device
   layer only as a fallback; the production path must be the D3D8 → DXVK → Vulkan path.

## 6. Status classification

* D3D8 → DXVK → Vulkan (production renderer for the engine): NOT VERIFIED (build scripts and
  vendored DXVK fork are not present on this branch).
* Standalone native Vulkan renderer + Android `VulkanDisplay` device layer (2D UI drawing,
  diagnostic scene): implemented source-level, build-verified only in CI.
* GLES backend: excluded by decision.
