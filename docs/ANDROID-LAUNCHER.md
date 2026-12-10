# Android launcher and storage

## Goal

The player picks the game installation and a user-data folder. The engine runs from the selected
path; nothing is copied into the app's private storage.

## Storage model

- `MANAGE_EXTERNAL_STORAGE` ("All files access") on Android 11+; `READ_EXTERNAL_STORAGE` /
  `WRITE_EXTERNAL_STORAGE` on older releases. The engine uses POSIX `open`/`stat`/`opendir`, so a
  Storage Access Framework `content://` tree cannot be its root.
- `GameFolderPickerActivity` is a real-path browser. It starts at `/storage/emulated/0` and returns
  the absolute path of the chosen folder.
- `GameFolderValidator` looks for `INIZH.big` in the selected folder or its immediate subfolders.
  `Textures.big` / `Terrain.big` are a non-fatal warning: the game can start without the optional
  base-game companions.
- `GameFolderStore` persists the resolved game root, the user folder and the presets with
  `commit()` so the game process can read them immediately.
- `AppStorage` uses `<shared storage>/Documents/GeneralsX` by default and creates `Save/`,
  `Replays/`, `ArchivedReplays/` and `Logs/`.
- `AppStorage.writeOptionsPreset` writes a first-run `Options.ini`; an existing file is left to the
  game.

## Launcher UI

- Storage status and a "Grant storage access" button.
- Game folder path and "Choose game folder".
- User folder path and "Choose user folder".
- Presets:
  - renderer: Vulkan (fixed; GLES is out of scope),
  - resolution: Auto (device), 1280x720, 1920x1080, 800x600,
  - audio on/off,
  - skip intro (`-quickstart`),
  - language.
- Play.

"Auto" is converted to the device's landscape pixel size before it reaches the engine. This
repository's `-xres`/`-yres` parser uses `atoi` and does not understand the reference engine's
`auto` token.

## Native contract

`NativePaths.setPaths(gamePath, userPath, arguments)`:

- sets `ZH_GAME_DIR` and `ZH_USER_DATA_DIR`;
- `chdir(userPath)`, so `Options.ini`, `Save/` and `Replays/` are relative to the user folder;
- validates the game directory with `stat` and logs the arguments;
- the future engine reads `ZH_GAME_DIR` / `-root` and `ZH_USER_DATA_DIR` / `-user`.

Arguments built by `LaunchArguments`:

```text
-root <game folder>
-user <user folder>
-xres <width>
-yres <height>
-quickstart        (when "Skip intro" is checked)
```

## Current limitation

The engine renderer and Android main are not linked into the APK yet. Play opens the Vulkan probe
with the selected paths; the launcher, permissions and path plumbing are ready for the engine.
