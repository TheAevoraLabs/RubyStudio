# Kiwi Launcher Specification & Studio Integration Notes

## 1. Overview
The Kiwi Launcher (`net.kiwi.launcher`) is an Android mod loader for Swordigo (`com.touchfoo.swordigo`).
It does not contain proprietary game assets. Instead, it extracts `libswordigo.so` and `libopenal-soft.so` from the installed vanilla Swordigo APK at launch, hooks the engine using GlossHook, redirects asset loading and save game directories, and exposes an embedded Lua scripting API and UI overlay system.

## 2. Mod Storage & Directory Structure
- Mods reside on Android device external storage:
  `/sdcard/Android/data/net.kiwi.launcher/files/mods/<id>/`
- Mod folder name is sanitized using:
  `raw.trim().replaceAll("[^a-zA-Z0-9._-]", "_")`
- A mod is valid if and only if `<mod>/properties.toml` exists with a non-empty `id` under `[mod]`.
- Mod root structure:
  ```
  <mod>/
  ├── properties.toml       # [mod] metadata
  ├── icon.png              # Optional mod icon
  ├── resources/            # Overridden or new game assets
  ├── saves/                # Managed by launcher; preserved across reinstalls
  └── data/                 # Managed by launcher / Lua fs API; preserved across reinstalls
  ```
  **CRITICAL:** Studio sync must NEVER delete, overwrite, or corrupt `saves/` or `data/`.

## 3. Mod Manifest (`properties.toml`)
The launcher parses TOML using simple regex patterns in `Util.parseTomlSection()`:
- Section header: `[mod]` (case-insensitive)
- Single-line string: `^\\s*(\\w+)\\s*=\\s*\"([^\"]*)\"\\s*$` or `'([^']*)'`
- Multiline string: `^\\s*(\\w+)\\s*=\\s*\"\"\"(.*)$` until closing `\"\"\"`
- Inline comments after values are NOT supported by the regex and will cause parsing failure. Comments must be on separate lines.
- Keys parsed:
  - `id`: Unique identifier (string, required)
  - `name`: Display name (falls back to `id` if missing)
  - `version`: Version string (optional)
  - `description`: Text or multiline markdown description (optional)
  - `screenshots`: Comma-separated list of screenshot URLs/filenames (optional)
  - `author`: Studio-supported author field

## 4. Asset Resolution Order (First Hit Wins)
1. Global external resources:
   `/sdcard/Android/data/net.kiwi.launcher/files/resources/<name>`
2. Mod resources:
   `/sdcard/Android/data/net.kiwi.launcher/files/mods/<id>/resources/<name>`
3. Vanilla Swordigo APK assets (`assets/resources/<name>`).

File types intercepted by GlossHook:
- `NewByteBufferFromAndroidAsset`: `.scl`, `.scene`, `.pvr`, `.pod`
- `BinaryFile::Open`: gzip-compressed scene/level binaries
- `GetAudioFileData`: `.wav` files (strictly validated 44-byte standard PCM 8/16-bit header)
- `FileExistsAtPath`: redirected for assets and `.gplayer` save files.

Engine asset queries always include the `resources/` prefix (e.g. `resources/world.scl`).

## 5. Lua API & Scripting Contract
Registered into Lua state:
- Standard libs: `table`, `math`, `debug`
- `Mini`: Character control and game hooks (`Mini.Character.GetWalkSpeed`, `SetWalkSpeed`, `StartJumping`, `Die`, `Swing`, etc.)
- `OverlayController` / `ButtonController`: Custom HUD/GUI creation (`NewButton`, `NewOverlay`, `NewDrawer`, `NewSeekBar`, `NewTextInput`, `RemoveAll`, `HideAll`)
- `io`, `fs`, `os`: Virtual filesystem mapped via `PathParser`:
  - `ExternalFiles/`, `Files/` -> `<mod>/data/`
  - `Documents/`, `Saves/` -> `<mod>/saves/`
  - `resources/` -> `<mod>/resources/`
  - Mod root files `properties.toml` and `icon.png` are strictly read-only.
