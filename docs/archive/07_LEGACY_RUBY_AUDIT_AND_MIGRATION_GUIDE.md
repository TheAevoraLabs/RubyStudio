> Historical design notes. Use the [current architecture](../architecture.md) and [build instructions](../../README.md) for RubyGX today.

# 07 — Legacy Ruby & SwordigoDesktop Audit & Migration Guide

**Package Identifier**: `in.aevora.neo`  
**Internal Project**: RubyNeo  
**Public Identity**: Ruby / Ruby GX  
**Credit**: Quantum Creeper / Aevora Labs  

---

## 1. Executive Summary & Design Continuity

RubyNeo is **not** a departure from the visual identity and layout philosophy of Ruby GG. The **outer theme, frameless dark chassis, docking topologies, document tab bar, and UI ergonomics** are preserved directly from the original Ruby. 

What has been redesigned is the **internal engine bridge**:
- **OLD**: A 372 KB monolithic OpenGL widget (`viewport_3d_widget.cpp`) attempting to simulate shaders, raycasting, physics, and rendering inside Qt Widgets, coupled with a brittle Dynarmic JIT IPC bridge (`engine_pod.cpp`, `pod_ipc.cpp`).
- **NEW**: The outer Qt 6 chassis and docks remain identical, but the central 3D viewport is an embedded native ReCaver OS container communicating via the stable C ABI (`ReCaverAPI.h`), rendering at 120Hz/240Hz unlocked with native Dear ImGui + ImGuizmo overlays.

---

## 2. Complete Codebase Extraction & Modular Layout

All tools, platforms, utilities, and panels from `SwordigoDesktop/src/` are now categorized into modular, folder-separated subsystems:

```
src/
├── app/
│   └── main.cpp                         # CLI dispatcher & QApplication entry
├── caver_bridge/
│   ├── ReCaverAPI.h                     # Stable C ABI export/import
│   └── ReCaverMock.cpp                  # Standalone fallback mock
├── codeedit/
│   ├── Cargo.toml                       # Standalone Rust GPUI crate
│   └── src/main.rs                      # Sister-file code/shader editor
├── database/                            # [Caver::Ruby::Database]
│   ├── filerift_ls.*                    # Asset discovery & listing
│   └── swordigo_engine_db.*             # Game engine metadata & entity database
├── math/                                # [Caver::Ruby::Math]
│   ├── ruby_math.h                      # GL matrices & quaternions
│   ├── raymath.h / rcamera.h            # Raymath and camera math
│   └── par_shapes.h                     # Parametric procedural shapes
├── platform/                            # [Caver::Ruby::Platform]
│   ├── desktop/                         # Desktop integration, paths, display, crash dialog
│   ├── fonts/                           # Font fallback & FontAwesome 6 glyphs
│   ├── input/                           # Controller mapping & input configuration
│   ├── io/                              # Asynchronous worker I/O thread pool
│   ├── texture/                         # ASTC / PVR / ETC1 hardware texture decoding
│   └── scene_orientation.*              # Display geometry & screen orientation
├── project/                             # [Caver::Ruby::Project]
│   ├── project_context.*                # Workspace environment
│   ├── rbp_format.*                     # RBP project specification
│   ├── ruby_project.*                   # Mod project manager
│   ├── toml_sync.*                      # Configuration synchronization
│   └── diff/                            # [Caver::Ruby::Project::Diff]
│       ├── diff_cache.*                 # Hash delta caching
│       ├── diff_hash.*                  # XXHash / SHA validation
│       └── vanilla_manifest.*           # Clean stock asset manifests
├── studio/
│   ├── dialogs/                         # New file, model convert, doc viewer dialogs
│   ├── panels/                          # [Caver::Ruby::Panels]
│   │   ├── asset_browser_panel.*        # Asset Browser dock
│   │   ├── scene_hierarchy_panel.*      # Scene Hierarchy tree dock
│   │   ├── inspector_panel.*            # Properties Inspector dock
│   │   ├── console_panel.*              # Console log output dock
│   │   ├── texture_viewer_panel.*       # 2D Texture Viewer dock
│   │   ├── audio_viewer_panel.*         # Audio playback dock
│   │   ├── lighting_panel.*             # Scene lighting dock
│   │   ├── local_history_panel.*        # Local undo/redo snapshot dock
│   │   ├── template_palette_panel.*     # Entity template palette dock
│   │   ├── template_inspector_panel.*   # Template property override dock
│   │   └── animation_control_bar.*      # Animation timeline bar dock
│   ├── qml/                             # Touch QML components & Theme.qml
│   └── widgets/                         # [RubyEditor]
│       ├── RubyMainWindow.*             # The complete outer chassis & docking layout
│       ├── ruby_title_bar.*             # Custom frameless title bar with painted vector glyphs
│       └── studio_idle_widget.*         # Aurora & ruby emblem empty-state backdrop
├── theme/                               # [Caver::Ruby::Theme]
│   └── ruby_theme.h                     # DarkStudio & LightStudio palettes
└── tools/                               # [Caver::Ruby::Tools]
    ├── formats/                         # POD, GLTF, FBX, OBJ, ANI loaders & converters
    ├── geometry/                        # Boulder, BoulderX, RubyMesh, RubyWater
    ├── ground_mesh/                     # Ground Mesh Studio & 2D polygon canvas
    ├── image/                           # STB / PVR / ETC1 image decoding
    ├── infra/                           # Parallel-for, RBSrc, APK session, CLI, MCP
    ├── scene/                           # Scene loader, schemas, collision, entity, terrain
    └── spline/                          # Roller Zypher spline extruder & Catmull-Rom RMF
```

---

## 3. The Outer Layout & Theming Contract

### The Frameless Dark Studio Chassis (`RubyMainWindow`)
The window retains the exact visual hierarchy of Ruby GG:
1. **Frameless Title Bar (`RubyTitleBar`)**:
   - Menu bar embedded directly inside the title bar.
   - Window control icons (minimize, maximize/restore, close) are **painted via `QPainter`**, avoiding missing font glyph issues on Linux/KDE/Wayland.
   - Smooth window dragging and double-click to maximize.
2. **Central Multi-Document Workspace**:
   - `StudioIdleWidget`: When no document or project is loaded, a calm aurora backdrop with an orbiting ruby emblem and light motes is displayed.
   - `QTabBar` (Document Bar): Sits directly above the viewing modes, displaying one closable tab per open level, model, or script.
   - `QTabWidget` (Viewing Modes):
     - **3D Viewport**: ReCaver native window container + model status badge top bar.
     - **Script IDE**: Text/shader editing tab.
     - **Texture Viewer**: 2D asset preview tab.
     - **Scene Tools**: Ground Mesh Studio polygon authoring tab.
3. **Docking Topology**:
   - **Left**: Scene Hierarchy (tabbed with Template Palette).
   - **Right**: Properties Inspector (tabbed with Lighting & Environment).
   - **Bottom**: Asset Browser (tabbed with Console, Local History, and Animation Timeline).

---

## 4. Namespace Mapping Table

| Subsystem | Target Namespace | Backwards-Compatibility Alias |
| :--- | :--- | :--- |
| **Studio Chassis & Window** | `RubyEditor` | `namespace ruby::editor = ::RubyEditor;` |
| **Theme Engine** | `Caver::Ruby::Theme` | `namespace ruby::theme = ::Caver::Ruby::Theme;` |
| **Math & Projections** | `Caver::Ruby::Math` | `namespace ruby::math = ::Caver::Ruby::Math;` |
| **Tools (All Modules)** | `Caver::Ruby::Tools` | `namespace ruby::tools = ::Caver::Ruby::Tools;` |
| **Spline / Zypher** | `Caver::Ruby::Tools::Spline` | `namespace ruby::tools::spline = ...;` |
| **Geometry & Mesh** | `Caver::Ruby::Tools::Geometry`| `namespace ruby::tools::geometry = ...;` |
| **Formats (POD/GLTF)** | `Caver::Ruby::Tools::Formats` | `namespace ruby::tools::formats = ...;` |
| **Scene & Level Data** | `Caver::Ruby::Tools::Scene` | `namespace ruby::tools::scene = ...;` |
| **Platform Abstractions** | `Caver::Ruby::Platform` | `namespace ruby::platform = ...;` |
| **Studio Panels** | `Caver::Ruby::Panels` | `namespace ruby::panels = ::Caver::Ruby::Panels;` |
| **Project & Diff** | `Caver::Ruby::Project` | `namespace ruby::project = ...;` |
| **Database** | `Caver::Ruby::Database` | `namespace ruby::db = ...;` |

---

## 5. Rules for AI Agents

1. **Keep the Layout, Replace the Engine**: Do not modify the docking topology or remove panels without user request. Only replace internal dummy/duplicate viewport widgets with ReCaver calls.
2. **Never Port Legacy 3D Shaders to Qt**: Shaders (`.vert`, `.frag`) belong in `CaverEngine/engine/caver/render/`, not in RubyNeo widgets.
3. **Always Follow Namespaces**: When adding or linking tools, use `Caver::Ruby::*` and `RubyEditor::*`.
4. **Use `tools/package_desktop.sh`**: Verify packaging and AppDir assembly after any architectural modification.
