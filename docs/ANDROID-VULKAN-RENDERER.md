# Android renderer — Vulkan-only plan

## Decision

The Android renderer uses the Vulkan path only. GLES is out of scope:

- no `Gles*` sources,
- no `gles_backend` target,
- no `ZH_RENDERER_GLES_ONLY`,
- no runtime renderer switch.

The build defines `ZH_RENDERER_VULKAN_ONLY=1` and `ANDROID_RENDERER_BACKEND=VULKAN`.

## Current state

- The app renderer now has a textured 3D scene path: `scene3d_tex.vert` /
  `scene3d_tex.frag`, a per-draw descriptor set, alpha blending and a 64x64
  procedural checker texture for the terrain demo.
- The engine-off APK no longer references `GameMain`, `CreateGameEngine` or
  `AndroidInputPushTouch`; the CI build and the engine-linked build are both green.
- `Core/Libraries/Source/WWVegas/WW3D2` is the D3D8 renderer (`dx8wrapper.cpp`,
  `Direct3DCreate8`, `IDirect3DDevice8`).
- `IRenderBackend` / `DX8Backend` only abstract initialization, begin/end scene, clear,
  viewport, gamma and lighting. The draw path still calls D3D8 directly.
- The Android APK currently ships only the Vulkan probe.
- `WWAudio` and `WWDownload` now build for `arm64-v8a`; `WWDownload`'s FTP client is
  stubbed on POSIX because the Windows Winsock implementation is not portable.

## Reference Vulkan path

The reference (`Generals-Reforged-Android`) builds a `posixd3d9` static library from
`GameEngineDevice/Source/PosixDevice/Render/*.cpp`, excluding `Gles*`, `SdlHazardCloud*`
and `SdlReachOverlay*`. It links:

```text
SDL3::SDL3-static sdl3shadercompile engineshader ffshader ffvertex postprocess
```

The reference target defines `ZH_RENDERER_VULKAN_ONLY=1` and
`ANDROID_RENDERER_BACKEND=VULKAN`. Its key files are:

| File | Role |
| --- | --- |
| `PosixDirect3D9.cpp` | `Direct3DCreate9` entry point |
| `PosixDevice9.cpp` | `IDirect3DDevice9` implementation |
| `SdlGpuFrame.cpp` | SDL_GPU Vulkan device, swapchain and command buffers |
| `SdlProgramCache.cpp` | shader/pipeline cache |
| `SdlResourceMirror.cpp` | resource upload and lifetime |
| `PosixResources9.cpp` | D3D9-shaped texture/surface resources |
| `GraphicsBackend.cpp` | selects Vulkan; the GLES branch is not compiled here |

The D3D9-shaped headers live in `Platform/PosixD3D9/` and include
`Platform/RenderTypes.h`, `Platform/D3D9Posix.h` and `Platform/D3D9PosixMath.h`. Those six
headers are vendored in this repository and pass an Android NDK syntax check.

## Integration options

### A. Port the reference D3D9 renderer (preferred)

Copy the reference's D3D9 `WW3D2`, the Vulkan-only `PosixDevice/Render` sources, the
`Platform` headers, `sdl3shadercompile`, the shader libraries and SDL3. Build `posixd3d9`
and link `WW3D2` against it.

- Matches the tested reference path.
- No D3D8/D3D9 translation layer to maintain.
- Large merge: the reference `WW3D2` has ~315 files against 174 here.

### B. Keep D3D8 and add a d3d8to9 proxy

Vendor crosire's `d3d8to9` proxy and map `Direct3DCreate8` / `IDirect3DDevice8` onto the
reference's `IDirect3D9` / `IDirect3DDevice9`.

- Smaller change to `WW3D2`.
- Adds a translation layer and must track D3D8/D3D9 semantic gaps.
- The reference removed its own `d3d8to9` proxy when it moved `WW3D2` to D3D9, so this
  path is not covered by the reference's tests.

**Recommendation: A.** Use B only if the `WW3D2` merge proves too disruptive.

## Phases

1. Vendor `Platform/PosixD3D9` and the Vulkan-only `PosixDevice/Render` sources; add SDL3
   and the shader targets; build `posixd3d9` for `arm64-v8a`.
2. Port the D3D9 `WW3D2` (option A) or wire the `d3d8to9` proxy (option B).
3. Replace `DX8Backend` with a `VulkanBackend` that owns `posixd3d9` and the SDL_GPU
   device.
4. Integrate SDL3 window/input (`SDLActivity` / `SDL_main`) and present the first game
   frame.
5. Validate on a Vulkan 1.0+ device. Keep GLES out of the build.

## Non-goals

- No GLES fallback and no runtime renderer selection.
- No game assets in the repository.
- No changes to the Windows D3D8 renderer while the Android path is being brought up.
