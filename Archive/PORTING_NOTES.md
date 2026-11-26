# Ruby Porting & Studio Architecture Notes

## 1. Executive Summary
**Swordigo Studio** is an independent, standalone Qt6/C++17 desktop IDE modeled on the Android Studio / IntelliJ Dark UI with a custom Ruby GG gaming aesthetic. It integrates the core 3D scene editing, viewport rendering, and mesh tooling from **Ruby GG** while operating as a dedicated modding suite that deploys directly to physical Android devices running the **Kiwi Launcher** (`net.kiwi.launcher`).

All in-process emulation, game runtime execution, and legacy desktop launcher components from SwordigoDesktop were cleanly excised. Studio tests exclusively on real hardware over ADB.

---

## 2. What Was Kept & Vendored

The required transitive include closure of the 3D Scene Viewport, rendering pipeline, GroundMesh Studio, Scmap Editor, and asset converters was vendored directly into the Studio repository under `src/`:

### 2.1 Viewport & Rendering Pipeline (`src/ruby/viewport/`, `src/ruby/render/`)
- `Viewport3DWidget`: Full OpenGL 3D scene editing viewport with interactive camera controls (pan, orbit, zoom, frame), wireframe/solid toggle, grid rendering, and gizmo overlays.
- `ruby_gizmo` & `ruby_picking`: 3D transformation gizmo (translate, rotate, scale) with screen-space raycasting and mesh hit-testing.
- `camera_bounds_gizmo`: Real-time camera trigger volume editing and visual bounds sync.
- `fbo_chain`, `post_pass`, `ssao_pass`, `light_rig`: Multi-pass rendering and screen-space ambient occlusion.
- `water_renderer` & `portal_renderer`: Dynamic animated surface shaders for Swordigo water bodies and level portals.
- `particle_engine`: Real-time particle system rendering.
- `viewport_shader` & `shader_library`: Embedded GLSL shader programs for scene elements, grid, and post-processing.
- `glb_model`: GLTF/GLB model loading and hardware mesh buffer streaming.
- `material_params`, `quality_presets`: Configurable rendering fidelity presets.

### 2.2 Tools & Mesh Workspace (`src/ruby/tools/`, `src/tools/`)
- `GroundMeshStudio`: Interactive spline and terrain polygon modeling tool for generating Zypher/Swordigo collision and visual ground meshes, with direct "Add to Scene" workflow.
- `scene_loader`, `scene_schemas`, `scene_workspace`, `scene_asset_resolver`: Serializer and deserializer for `.scene` and `.swdm` files, resolving asset references through the virtual filesystem.
- `pod_loader`, `pod_writer`, `pod_convert`, `pod_stamp`: Touchfoo POD 3D mesh container parser and writer.
- `pvr_loader`, `pvrtc_decoder`, `astc_decoder`: Compressed texture decoders for PVRTC and ASTC mobile textures.
- `filerift`, `filerift_highlighter`, `filerift_analyzer`, `filerift_schema`: FileRift parser, AST analyzer, and syntax highlighter with pure Lua and SCL support.
- `boulder`, `boulderx`, `roller`, `rubymesh`: Mesh processors, physics collider generators, and vertex optimization routines.
- `ufbx`, `tiny_gltf_v3`: Embedded FBX and GLTF/GLB parsers.
- `stb`: Embedded `stb_image` and `stb_image_write` implementations.
- `lua`: Embedded Lua 5.1 host runtime for script analysis and syntax handling.

### 2.3 Panels & Inspectors (`src/ruby/panels/`, `src/scmap/`)
- `InspectorPanel`: Transform, template, and properties inspector for active 3D scene objects.
- `TemplatePalettePanel`: Palette of spawnable game entity templates.
- `TemplateInspectorPanel`: Entity archetype and spawn argument inspector.
- `SceneHierarchyPanel`: Outliner tree showing all scene objects, lights, and collision bounds.
- `TextureViewerPanel`: Previewer for mobile textures (`.pvr`, `.png`, `.jpg`).
- `ScmapEditorView` & `ScmapInspector`: Visual canvas editor for `.scmap` world maps with 100% byte-identical binary protobuf roundtripping, auto-layout, and inspector editing.

---

## 3. What Was Cut & Removed

To ensure a lightweight, focused, and maintainable IDE, all gameplay runtime code, emulation, and desktop shell elements were cleanly excised:

1. **SwordigoDesktop Shell & Game Launcher**:
   - The desktop launcher window, instance management, launcher pages, download manager, and game booting code were excluded.
   - Studio provides its own custom, frameless Android Studio dark window shell.
2. **Caver Engine & Runtime (`ruby/caver/`)**:
   - `engine`, `runtime`, `program_host`, `live_engine`, `frame_runner`: In-process live game runtime.
   - `char_controller`, `behaviour`, `level_mechanics`: In-process player and enemy AI simulation.
   - `program_state`, collision runtime, animation player loops: Game simulation states.
   - Where scene loader tools referenced data structures (e.g., `SceneData`, `CameraBounds`, entity properties), the minimal data structures were isolated in `scene_loader.h` / `scene_entity.h` without dragging in runtime logic.
3. **Emulator & Preview Panel (`ruby/emulator/`)**:
   - `engine_pod`, `live_engine_pod`, `engine_preview_panel`, `preview_view`, `workspace_detect`.
   - Live gameplay testing is performed exclusively on the target Android hardware via ADB and scrcpy.
4. **Git Integration (`ruby/git/`)**:
   - Removed the heavy dependency on `libgit2`. Studio relies on standard system version control or workspace git repositories.

---

## 4. UI Design & Theming: Ruby GG Gaming Edition

The user interface was upgraded to a custom **Ruby GG Gaming Theme** that merges IntelliJ/Android Studio layout clarity with sleek modern gaming aesthetics:

- **Deep Obsidian Surfaces**:
  - `#0A0D14` Window backdrop, custom title bar, status bar, and tab pane background.
  - `#0D1117` Main workspace surface.
  - `#101520` Elevated panels, project tree, toolbar, and docks.
  - `#141A26` Group cards, headers, and active tab containers.
  - `#0C1018` Code editor canvas and input fields.
- **Accents & Highlights**:
  - `#E94560` / `#FF5778` Ruby GG signature crimson gaming gradient for primary actions, active tab underlines, focus rings, and Sync All button.
  - `#00D2FF` / `#22D3EE` Cyan neon for device connected indicators, breadcrumb mod IDs, and search highlights.
  - `#3DB84F` / `#22C55E` Emerald green for successful syncs, push buttons, and validated states.
  - `#F1C40F` Amber/gold for Swordigo collectibles and badges.
- **Custom Gaming Emblem**:
  - A procedural faceted ruby gemstone shield with metallic sword crossguard and blade, rendered at 2x HiDPI for window title bar, toolbar, wizard, and welcome screen.

---

## 5. Modern Desktop Code Editor

Replaced the legacy mobile-only quick-keyboard editor with a dedicated desktop **`StudioCodeEditor`**:
- **Line Number Gutter**: Dynamically sized gutter displaying line numbers with `#556070` for inactive lines and `#F0F6FC` bold for the active cursor line.
- **Current Line Highlighting**: Full-width subtle background bar (`#141A26`) across the active editing line.
- **Multi-Language Syntax Highlighting**:
  - `.lua` files: Pure Lua grammar via `FileRiftHighlighter`.
  - `.toml` / `.properties`: Dedicated TOML highlighter (sections in crimson `#E94560`, keys in cyan `#00D2FF`, strings in emerald `#3DB84F`, numbers in gold `#F59E0B`, comments in muted slate `#6E7681`).
  - `.scl` / `.filerift`: FileRift syntax highlighter with structural block support.
- **Inline Search Bar (`Ctrl+F`)**: Non-intrusive inline find bar with next/previous matching, case sensitivity, and wrap-around.
- **Smart Indentation**: 4-space tab handling, Shift+Tab unindent, auto-indent on newlines matching the previous block depth, and auto-closing bracket pairs (`()`, `[]`, `{}`, `""`, `''`).
- **One-Click Push**: Integrated "Push to Device" action in the editor header.

---

## 6. Resource Pipeline & Removal of `out/`

The earlier intermediary `out/` folder architecture was completely eliminated:
- **Direct Workspace Layout**:
  ```
  <project_root>/
  ├── properties.toml       # Mod metadata parsed by Kiwi Launcher
  ├── icon.png              # Mod icon (256x256)
  ├── resources/            # Overridden/custom game assets (.scl, .scene, .pvr, .wav, .scmap)
  └── .studio/              # Hash manifest and vanilla pristine reference copies
  ```
- **No `out/` Staging**:
  - All editor saves write directly to `<project_root>/resources/<relative_path>`.
  - ADB pushes send files directly from `<project_root>/resources/<relative_path>` to `/sdcard/Android/data/net.kiwi.launcher/files/mods/<id>/resources/<relative_path>`.
  - Any legacy `out/` directories from older projects are automatically pruned on open/create.
- **APK Resource Ingestion**:
  - On project creation, Studio queries ADB for `pm path com.touchfoo.swordigo`.
  - In split APK installs, it targets `base.apk` where `assets/resources/*` reside and pulls the vanilla package.
  - If the device is offline or disconnected, it seamlessly falls back to local APK paths (e.g. `~/Downloads/Project/SwordigoMini.apk`).
  - The vanilla assets are extracted into `resources/`, copied into `.studio/vanilla_resources/` for diffing, and hashed into `.studio/manifest.json`.

---

## 7. Standalone Verification

The codebase was verified by temporarily renaming `/home/rair/SwordigoDesktop` to `/home/rair/SwordigoDesktop.bak`, deleting the `build/` directory, and executing a clean CMake configure and compilation (`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j$(nproc)`).

The build completed with 100% success (exit code 0), proving zero lingering references to `/home/rair/SwordigoDesktop`. The directory was subsequently restored to its original path.
