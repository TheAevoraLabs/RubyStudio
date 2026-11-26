# Swordigo Studio

> A standalone Qt6/C++17 desktop IDE and modding suite for [Swordigo](https://play.google.com/store/apps/details?id=com.touchfoo.swordigo), designed to create, edit, and deploy mods directly to Android devices via ADB through the [Kiwi Launcher](https://github.com/) (`net.kiwi.launcher`).

---

## Overview

**Swordigo Studio** is an independent desktop application modeled on the Android Studio / IntelliJ Dark UI with a custom **Ruby GG Gaming** aesthetic. It integrates a full 3D scene editing pipeline — viewport rendering, mesh tooling, scmap editing, asset converters, and Lua scripting support — while deploying exclusively to physical Android hardware over ADB. There is no in-process emulation or game runtime.

### Key Capabilities

| Feature | Description |
|---|---|
| **3D Scene Editor** | Full OpenGL viewport with interactive camera, transform gizmos, wireframe/solid modes, SSAO, and grid |
| **Scmap Editor** | Visual `.scmap` world map canvas with 100% byte-identical binary protobuf roundtripping |
| **Asset Pipeline** | Import/export POD, GLTF/GLB, FBX, OBJ; decode PVRTC & ASTC textures; batch conversion |
| **ADB Deployment** | One-click push of mod resources directly to the Kiwi Launcher's mod folder on-device |
| **Lua Support** | Embedded Lua 5.1 runtime for FileRift `.scl` script analysis, syntax highlighting, and API browsing |
| **Git Integration** | Local history and diff viewer via vendored `libgit2` |
| **Project Management** | New project wizard, mod manifest (`properties.toml`) editor, APK resource ingestion from the device |

---

## Architecture

```
SwordigoStudio/
├── src/
│   ├── main.cpp                    # Entry point
│   ├── studio/                     # Top-level IDE shell (main window, welcome dialog, project wizard)
│   ├── adb/                        # ADB device bridge (push, pull, device queries)
│   ├── editor/                     # Code editor widget (FileRift / Lua syntax)
│   ├── panels/                     # Console & project tree panels (top-level)
│   ├── scmap/                      # Scmap binary codec, canvas editor view, inspector
│   ├── ruby/                       # Vendored Ruby GG subsystems:
│   │   ├── core/                   #   ProjectContext, project settings, diff
│   │   ├── viewport/               #   Viewport3DWidget, gizmos, camera bounds, picking
│   │   ├── render/                 #   FBO chain, SSAO, post-processing, particle engine, shaders
│   │   ├── panels/                 #   Inspector, scene hierarchy, template palette, texture viewer, etc.
│   │   ├── tools/                  #   GroundMesh studio, Zypher splines, FileRift editor
│   │   ├── database/               #   SwordigoEngineDB, FileRift language server
│   │   ├── android/                #   Android/ADB session helpers
│   │   ├── graph/                  #   Node graph utilities
│   │   ├── math/                   #   3D math library
│   │   ├── theme/                  #   Ruby GG theme / style constants
│   │   ├── editor/                 #   Viewport-integrated editor helpers
│   │   ├── zauonlok/               #   Zauonlok format support
│   │   ├── docs/                   #   Embedded documentation
│   │   └── git/                    #   libgit2 vendored headers + utilities
│   ├── tools/                      # Asset tools: scene loader/writer, POD, GLTF, FBX, boulder, roller, rubymesh
│   ├── platform/                   # PVR/PVRTC/ASTC decoders, ZIP archive, OS integration
│   ├── lua/                        # Embedded Lua 5.1 interpreter source
│   └── stb/                        # stb_image / stb_image_write
├── tests/
│   ├── test_scmap_roundtrip.cpp    # Scmap binary roundtrip unit test
│   └── test_load_scene.cpp         # Scene file load/parse unit test
├── assets/                         # Application assets (fonts, icons, shaders)
├── projects/                       # Local mod projects (each is a Kiwi Launcher mod folder)
├── CMakeLists.txt
├── PORTING_NOTES.md                # Detailed porting & architecture decisions
└── LAUNCHER_NOTES.md               # Kiwi Launcher specification & Studio integration contract
```

---

## Build Requirements

| Dependency | Version | Notes |
|---|---|---|
| **CMake** | ≥ 3.16 | Build system |
| **C++ compiler** | C++17 | GCC 10+ or Clang 12+ |
| **Qt6** | 6.x | `Core`, `Gui`, `Widgets`, `OpenGLWidgets`, `Network`, `Concurrent` |
| **OpenGL** | Any | System OpenGL library |
| **ZLIB** | Any | System zlib |
| **libgit2** | ≥ 1.9 | Searched at `/usr/lib64`, `/usr/lib`, `/lib64`, `/lib` |

All other dependencies (Lua 5.1, stb, ufbx, tiny_gltf_v3) are **vendored** under `src/` and require no separate installation.

---

## Building

```bash
# Configure
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# Build (all targets: swordigo_studio + tests)
cmake --build build -j$(nproc)

# Binaries produced in build/bin/
#   build/bin/swordigo_studio
#   build/bin/test_scmap_roundtrip
#   build/bin/test_load_scene
```

> **Note:** The project has been verified to build cleanly as a completely standalone repository with no dependency on `SwordigoDesktop`.

---

## Running Tests

```bash
./build/bin/test_scmap_roundtrip
./build/bin/test_load_scene
```

---

## Mod Project Structure

Each mod project lives in `projects/<id>/` and mirrors the Kiwi Launcher's on-device layout:

```
projects/<id>/
├── properties.toml       # [mod] metadata (id, name, version, description, author)
├── project.json          # Studio project metadata (local only, not synced to device)
├── icon.png              # Optional mod icon
└── resources/            # Game assets that override the vanilla Swordigo APK
```

**`properties.toml` format** (TOML, parsed by the Kiwi Launcher's regex-based parser):
```toml
[mod]
id = "my_mod"
name = "My Mod"
version = "1.0"
author = "Author"
description = """
A multiline description.
"""
```

> ⚠️ Inline comments after values are **not** supported by the launcher's parser — put comments on their own line.

---

## ADB Deployment

Studio syncs mod resources directly to the Android device:

- **On-device path:** `/sdcard/Android/data/net.kiwi.launcher/files/mods/<id>/resources/`
- **Vanilla APK ingestion:** Studio pulls `base.apk` from the device via `pm path com.touchfoo.swordigo` and extracts `assets/resources/*` as a baseline. Falls back to a local APK if the device is offline.
- **Critical:** Studio never writes to `saves/` or `data/` on-device — these are managed exclusively by the launcher and Lua scripts.

### Asset Resolution Order (on-device, first hit wins)
1. Global: `/sdcard/Android/data/net.kiwi.launcher/files/resources/<name>`
2. Mod: `/sdcard/Android/data/net.kiwi.launcher/files/mods/<id>/resources/<name>`
3. Vanilla Swordigo APK: `assets/resources/<name>`

---

## Key Source Modules

### `src/studio/` — IDE Shell
- [`main_window.h`](file:///home/rair/SwordigoStudio/src/studio/main_window.h) — Frameless Android Studio-style main window, dock management, menu bar
- [`project_manager.h`](file:///home/rair/SwordigoStudio/src/studio/project_manager.h) — Mod project open/create/delete lifecycle
- [`new_project_wizard.h`](file:///home/rair/SwordigoStudio/src/studio/new_project_wizard.h) — New project wizard (APK ingestion, manifest init)
- [`studio_theme.h`](file:///home/rair/SwordigoStudio/src/studio/studio_theme.h) — Ruby GG gaming dark theme constants and Qt stylesheet

### `src/ruby/viewport/` — 3D Scene Viewport
- [`viewport_3d_widget.h`](file:///home/rair/SwordigoStudio/src/ruby/viewport/viewport_3d_widget.h) — Main OpenGL viewport widget (scene load, render, input, gizmos, drag-drop)
- [`ruby_gizmo.h`](file:///home/rair/SwordigoStudio/src/ruby/viewport/ruby_gizmo.h) — Translate/rotate/scale gizmo
- [`camera_bounds_gizmo.h`](file:///home/rair/SwordigoStudio/src/ruby/viewport/camera_bounds_gizmo.h) — Camera trigger volume editor
- [`ruby_picking.h`](file:///home/rair/SwordigoStudio/src/ruby/viewport/ruby_picking.h) — Screen-space raycasting and mesh hit-testing

### `src/ruby/render/` — Rendering Pipeline
- [`fbo_chain.h`](file:///home/rair/SwordigoStudio/src/ruby/render/fbo_chain.h) — Framebuffer object chain for multi-pass rendering
- [`ssao_pass.h`](file:///home/rair/SwordigoStudio/src/ruby/render/ssao_pass.h) — Screen-space ambient occlusion
- [`water_renderer.h`](file:///home/rair/SwordigoStudio/src/ruby/render/water_renderer.h) — Animated Swordigo water surfaces
- [`particle_engine.h`](file:///home/rair/SwordigoStudio/src/ruby/render/particle_engine.h) — Real-time particle system

### `src/scmap/` — World Map Editor
- [`scmap_codec.h`](file:///home/rair/SwordigoStudio/src/scmap/scmap_codec.h) — Binary protobuf encode/decode for `.scmap` files
- [`scmap_editor_view.h`](file:///home/rair/SwordigoStudio/src/scmap/scmap_editor_view.h) — Visual canvas editor for world maps
- [`scmap_inspector.h`](file:///home/rair/SwordigoStudio/src/scmap/scmap_inspector.h) — Property inspector for selected map nodes

### `src/tools/` — Asset Pipeline
- [`scene_loader.h`](file:///home/rair/SwordigoStudio/src/tools/scene_loader.h) — `.scene` / `.swdm` file serializer/deserializer
- [`pod_loader.h`](file:///home/rair/SwordigoStudio/src/tools/pod_loader.h) / [`pod_writer.h`](file:///home/rair/SwordigoStudio/src/tools/pod_writer.h) — Touchfoo POD 3D mesh container
- [`gltf_bridge.h`](file:///home/rair/SwordigoStudio/src/tools/gltf_bridge.h) — GLTF/GLB import and export bridge
- [`fbx_import.h`](file:///home/rair/SwordigoStudio/src/tools/fbx_import.h) — FBX import via embedded ufbx
- [`filerift.h`](file:///home/rair/SwordigoStudio/src/tools/filerift.h) — FileRift (`.scl`) parser and AST analyzer
- [`batch_converter.h`](file:///home/rair/SwordigoStudio/src/tools/batch_converter.h) — Headless batch asset conversion

### `src/adb/` — Android Bridge
- [`adb_manager.h`](file:///home/rair/SwordigoStudio/src/adb/adb_manager.h) — ADB device enumeration, file push/pull, shell command execution

---

## Lua Scripting (Kiwi Launcher Contract)

Mods can include Lua scripts that run inside the Kiwi Launcher on-device. Studio provides syntax highlighting and API completion for the launcher's Lua API surface:

- `Mini` — Character control hooks (`GetWalkSpeed`, `SetWalkSpeed`, `StartJumping`, `Die`, `Swing`, …)
- `OverlayController` / `ButtonController` — Custom HUD/GUI (`NewButton`, `NewOverlay`, `NewDrawer`, `NewSeekBar`, …)
- `io`, `fs`, `os` — Virtual filesystem mapped to `<mod>/data/`, `<mod>/saves/`, `<mod>/resources/`
- Standard: `table`, `math`, `debug`

---

## Theme & UI

The IDE uses a **Ruby GG Gaming Dark** palette:

| Role | Hex | Usage |
|---|---|---|
| Window backdrop | `#0A0D14` | Title bar, status bar, tab pane bg |
| Workspace surface | `#0D1117` | Main content area |
| Elevated panels | `#101520` | Project tree, toolbar, docks |
| Group / active tab | `#141A26` | Panel headers, active containers |
| Code canvas | `#0C1018` | Code editor, input fields |
| Primary accent | `#E94560` / `#FF5778` | Sync buttons, active tabs, focus rings |
| Device connected | `#00D2FF` / `#22D3EE` | ADB status indicator, breadcrumbs |
| Success / Push | `#3DB84F` / `#22C55E` | Sync success, push button |
| Gold / Collectible | `#F1C40F` | Swordigo collectible badges |

---

## Further Reading

- [`PORTING_NOTES.md`](file:///home/rair/SwordigoStudio/PORTING_NOTES.md) — Full porting history: what was kept, vendored, and removed from Ruby GG; UI design; project structure decisions; standalone build verification.
- [`LAUNCHER_NOTES.md`](file:///home/rair/SwordigoStudio/LAUNCHER_NOTES.md) — Kiwi Launcher specification: mod manifest format, asset resolution order, Lua API contract, ADB session protocol, APK ingestion flow.
- [`src/ruby/RUBY_PERF_CHARTER.md`](file:///home/rair/SwordigoStudio/src/ruby/RUBY_PERF_CHARTER.md) — Ruby GG performance charter and profiling guidelines.
