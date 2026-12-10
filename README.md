# RubyNeo

**RubyNeo** (`in.aevora.ruby` / `in.aevora.neo`) is the source-available **Qt 6** modding and scene authoring suite for **CaverEngine** (ReCaver), built for both desktop and mobile workflows:

- **Ruby Studio** — Desktop editor for Linux and Windows built with **Qt 6 Widgets** and **ReCaver OpenGL 3.3**.
- **Ruby Touch** — Android (`arm64-v8a`) mobile editor built with **Qt 6 QML**, **ReCaver Vulkan Pro Vanilla**, and an isolated **`libswordigo.so` scene launcher** for on-device playtesting.

---

## License and Scope

This repository contains **only the RubyNeo editor shell** under the **[AevoraOpenSource License (AOSL-1.0)](LICENSE)**.

- **RubyNeo (This Repository)**: Source-available Qt 6 desktop and mobile editor shell (`AOSL-1.0` — GPLv3-aligned copyleft for third parties, with reserved commercial/relicensing rights for Aevora Labs).
- **CaverEngine (External Dependency)**: Closed-source native C++ runtime, renderer, scene graph, and physics engine governed by its own proprietary license. **CaverEngine is not bundled, mirrored, or forked here.**

---

## Features

### Ruby Studio (Desktop — Linux / Windows)
- **Native ReCaver Viewport (`RecaverViewport`)**: Embeds `Caver::Editor::EditorSession` and `Caver::Editor::EditorViewport` inside a Qt 6 `QOpenGLWidget` with OpenGL 3.3, supporting live 2D/3D simulation, object picking, transform gizmos, and camera controls. Normal clicks tolerate small misses near terrain. **Alt-click** or **Select Under Cursor** in the viewport menu lists overlapping objects and previews the highlighted object.
- **Folder workspaces**: Open a loose folder and RubyGX restores its scene tabs from `.studio/session.json` at the next launch. Scene assets come from the scene's own workspace and the configured game asset library. **Add Folder as Project** registers an existing folder in place using hidden project metadata.
- **Scene authoring**: Select and copy object batches between scene tabs, drop GLB or POD models into the viewport, or use the Add Object picker beside Search Everywhere to browse models, prefabs, libraries, and primitives. Right-click a static model in the viewport or outliner to add Jolt collision.
- **Scene & Component Authoring**: Search the outliner by object, template, or component. The **Components** tab uses ReCaver's protobuf schema for typed properties, references, and FileRift source editing. Create instance overrides, revert to the template, and paste component bundles with their linked dependencies. Scene edits support undo and redo.
- **Native Ground Mesh Authoring** — Choose **Caver** in Ground Mesh Studio or the viewport terrain tools. The Zenith slot uses the engine's plain and rounded-hat bake, with editable width, seed, horizontal noise, and texture mappings. Edit an authored Caver object's Generator or Texture Mapping component to rebake the mesh in the same undo step. Terrain inspection shows local, inherited, and overridden components in the Recipe tab. Toggle material regions and collision input overlays while editing the outline.
- **Desktop Workspaces and Runtime Inspection**: The Scene Outliner, Inspector, WorldMesh, Assets, and Runtime docks can move independently. **View → Workspaces → Debug** opens runtime diagnostics and Output together. The Runtime dock follows editor selection or a named live object and displays read-only physics, AI, Lua, animation, camera, and renderer state.
- **Blender Bridge**: Open GLB, WorldMesh and POD in Blender. Save from Blender directly to Ruby, with recovery files, POD clip support and a GLB copy option. See the [RubyForge workflow](tools/blender/README.md).
- **Runtime Model Cooking**: Use **Optimize for Runtime** in the model viewer or Asset Browser to build a sibling `.glbo` for ReCaver. Ruby edits the source GLB and shows the cook report in Output. Use **View → Preview Mesh LOD** to see distance-dependent detail in the model and scene viewports.
- **WorldMesh & Terrain Authoring**: Dedicated `WorldMesh` panel and viewport tool (`world_mesh_viewport_tool`), plus terrain, water, portal, lighting, and post-processing toolchains.
- **FileRift & Lua Tooling**: Integrated FileRift schema analyzer, syntax highlighter, virtual text buffer, and Lua script IDE (`script_ide_widget`).
- **World Map Authoring**: The `.scmap` editor uses Caver's map placement and sprite rules. In Move mode (`M`), drag linked nodes along the eight supported portal directions. Pan on both axes and zoom around the cursor. Inspect one-way routes, field values, and unreachable or overlapping nodes.
- **Asset & Project Management**: Project manager, `.gamedata` editor, GLB/POD model conversion (`model_convert_dialog`), APK session panel, and `libgit2` integration.
- **No-Engine Compatibility Mode**: Optional `legacy` CMake preset (`-DENABLE_RECAVER=OFF`) builds `ruby_legacy_studio` without an upstream `CaverEngine` checkout.

### Ruby Touch (Android `arm64-v8a`)
- **Touch-First Qt 6 QML Workspace**: Responsive mobile UI (`src/mobile/qml/`) with hierarchy/inspector drawers, file browser, texture/audio viewers, code editor (`CodeEditorActivity`), and project workcenter.
- **Native Touch Viewport**: Uses Caver's hosted Vulkan Pro Vanilla renderer and an EGL compatibility path. Project Files open in the shared Ruby workspace. Scene and POD/GLB loading reports status over the landscape viewport, with mesh inspection and Caver, Zypher and Boulder terrain editing.
- **In-Viewport Simulation & Touch Controls**: Orbit, pan, zoom, game-view camera, transform gizmo pad, and live Play/Pause/Stop simulation controls inside the editor viewport.
- **Scene Launcher (`GameActivity` + `ruby_runner`)**: Launches the unmodified `libswordigo.so` runtime in a dedicated `:game` process (`android:process=":game"`) and injects the active scene via `ruby_runner` for instant on-device playtesting.

---

## Architecture Overview

RubyNeo **never forks CaverEngine**. All engine-side editor integration lives upstream behind `#if defined(RUBY_CAVER) && RUBY_CAVER` guards and is compiled directly from an external `CaverEngine` checkout (`-DCAVER_ENGINE_PATH=/path/to/CaverEngine`, defaulting to `../CaverEngine`).

```text
+-------------------------------------------------------------------------+
|                           RubyNeo Editor Shell                          |
|  - Desktop: Qt 6 Widgets (src/studio/, src/ruby/editor/)                |
|  - Android: Qt 6 QML (src/mobile/, src/mobile/qml/)                     |
+------------------------------------+------------------------------------+
                                     |
          +--------------------------+--------------------------+
          | Desktop (OpenGL 3.3)                                | Android arm64-v8a (GLES 1.1)
          v                                                     v
+-----------------------------------+     +-----------------------------------+
| cmake/ReCaverEditor.cmake         |     | libruby.so (CAVER_MOBILE_EDITOR)  |
| - recaver_editor (C++14)          |     | - EditorViewportTouch (GLESv1_CM) |
| - jolt_editor (C++17)             |     | - Offscreen EGLContext + FBO      |
| - CAVER_DESKTOP_EXPERIMENTAL=1    |     | - QQuickFramebufferObject bridge  |
| - QOpenGLWidget shared context    |     +-----------------------------------+
+-----------------------------------+                       |
                                                            | "Play Scene in Game"
                                                            v
                                          +-----------------------------------+
                                          | GameActivity (:game process)      |
                                          | - Untouched libswordigo.so        |
                                          | - ruby_runner scene hook          |
                                          +-----------------------------------+
```

### Repository Layout
- `src/main.cpp` — Desktop application entry point (`ruby_studio`).
- `src/studio/` — Desktop windowing, project dialogs, `RecaverViewport` (`QOpenGLWidget`), and `WorldMesh` viewport tool.
- `src/ruby/editor/` — Document routing, FileRift analyzer/highlighter, native inspector, components panel, and script IDE.
- `src/ruby/core/`, `src/ruby/database/` — Project context (`.rbp`/TOML), diff scanner, and engine/FileRift databases.
- `src/ruby/viewport/`, `src/ruby/render/` — Legacy Qt viewport and shader/lighting/post-processing helpers.
- `src/scmap/`, `src/gamedata/`, `src/tools/` — `.scmap` and `.gamedata` codecs, glTF/FBX/POD asset pipelines, and terrain generators.
- `src/mobile/` — Android Qt 6 QML application (`main_mobile.cpp`), `RubyQuickViewport`, file/audio/texture/settings bridges, and QML views/components.
- `android/` — Android manifest, Java activities (`RubyActivity`, `GameActivity`, `CodeEditorActivity`), native `ruby_runner` (`android/runner/`), prebuilt `arm64-v8a` runtime libraries, and `build_android.sh`.
- `cmake/ReCaverEditor.cmake` — Upstream `CaverEngine` (`RUBY_CAVER=1`) and `jolt_editor` build integration.
- `docs/architecture.md` — Additional notes on desktop presets, panels, and source layout.

---

## Build Instructions

### 1. Ruby Studio (Desktop — Linux)

#### Requirements
- `clang++` with GNU `libstdc++` (required for `ENABLE_RECAVER=ON` to match Qt 6's C++ ABI)
- CMake `>= 3.20`, Ninja, `pkg-config`
- Qt 6 (`Core`, `Gui`, `Widgets`, `OpenGLWidgets`, `Network`, `Concurrent`) and Qt Declarative (`QuickWidgets`, Qt Quick Controls, Qt Quick Layouts) for the native editor
- OpenGL / EGL, `zlib`, `SDL2`, `SDL3`, `OpenAL`, `libgit2`, `libmpg123`, `vorbisfile`
- An upstream `CaverEngine` checkout (for the native `editor` preset)

#### Native ReCaver Editor Build
```sh
cmake --preset editor -DCAVER_ENGINE_PATH=/path/to/CaverEngine
cmake --build --preset editor --parallel
./build/bin/ruby_studio
```

#### Legacy Shell Build (without `CaverEngine`)
```sh
cmake --preset legacy
cmake --build --preset legacy --parallel
./build/legacy/bin/ruby_legacy_studio
```

### 2. Ruby Studio (Desktop — Windows)

#### Requirements
- CMake `>= 3.20`, Ninja, `pkg-config` (or vcpkg / MSYS2 dependencies)
- Qt 6 (`Core`, `Gui`, `Widgets`, `OpenGLWidgets`, `Network`, `Concurrent`) and Qt Declarative (`QuickWidgets`, Qt Quick Controls, Qt Quick Layouts) for the native editor
- OpenGL, `zlib`, `libgit2`, `SDL3`, `libmpg123`, `vorbisfile`

Configure and build with CMake pointing to your Qt 6 installation and dependency prefix:
```powershell
cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.6.3/msvc2019_64" `
  -DENABLE_RECAVER=OFF
cmake --build build --parallel
```
> Note: Full upstream `ReCaverEditor.cmake` (`ENABLE_RECAVER=ON`) currently targets Linux Clang + GNU `libstdc++`.

### 3. Ruby Touch (Android `arm64-v8a`)

#### Requirements
- Android SDK & NDK (e.g., NDK r27d or r28+), `aapt2`, `d8`/`r8`, `zipalign`, `apksigner`
- Qt 6.6.3 for Android (`android_arm64_v8a`) and matching host Qt 6.6.3 (`linux_gcc_64`) with `Core`, `Gui`, `Qml`, `Quick`, `QuickControls2`, `Network`, `Svg`
- Upstream `CaverEngine` checkout (`CAVER_ENGINE_PATH`)
- Prebuilt `libswordigo.so` and `libopenal-soft.so` in `android/libs/arm64-v8a/` for `GameActivity` scene launching

#### Build and Package APK
```sh
export CAVER_ENGINE_PATH=/path/to/CaverEngine
./android/build_android.sh
```
The script configures CMake for `arm64-v8a`, builds `libruby.so` and `ruby_runner`, packages resources/DEX/native libraries, and outputs a signed APK (e.g., `build/RubyTouch-arm64-v8a.apk`).

---

## Attribution

Developed and maintained by **Quantum Creeper / Aevora Labs** (`TheAevoraLabs`).

Copyright (c) 2026 Aevora Labs (`TheAevoraLabs`) / Quantum Creeper.


## FileRift source editing

Scene, library, component, and template source share the engine's FileRift codec with CaverRift. Ruby shows bare source with short component names, themed Lua blocks, and source diagnostics. Preserved bytecode opens folded. Click its gutter arrow to inspect it, or use the Lua gutter arrow to fold source. The FileRift menu includes source formatting, a read-only protobuf view, and Markdown export. Open a CLI source file with a typed name such as `menu.scene.rift` or open a FileRift Markdown export.
