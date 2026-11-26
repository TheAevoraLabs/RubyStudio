> Historical design notes. Use the [current architecture](../architecture.md) and [build instructions](../../README.md) for RubyGX today.

# 06 — Implementation Roadmap & Milestone Verification

**Package Identifier**: `in.aevora.neo`  
**Internal Project**: RubyNeo  
**Public Identity**: Ruby / Ruby GX  
**Credit**: Quantum Creeper / Aevora Labs  

---

## 1. Phased Development Roadmap

```
  Phase 1: Foundation & C ABI
  [ReCaverAPI.h, CMake Scaffolding, CLI Dispatcher]
                 │
                 ▼
  Phase 2: Native Viewport & Chassis
  [Qt Widgets Layout, QWindow Container, 120Hz ReCaver Loop]
                 │
                 ▼
  Phase 3: QML Panels & Index-FM
  [QQuickWidget Integration, Touch Asset Browser, Themes]
                 │
                 ▼
  Phase 4: Ruby CodeEdit (Rust + GPUI)
  [GPUI Subprocess, Tree-sitter Syntax, IPC Hot-Reload]
                 │
                 ▼
  Phase 5: Asset Pipeline & Zypher Gen 3
  [Protobuf Reflection, roller.cpp Splines, Blender Live-Link]
                 │
                 ▼
  Phase 6: Play-In-Editor (PIE) & Release
  [Snapshot/Restore, Multi-Monitor Docks, AppImage/Windows]
```

---

## 2. Milestone Deliverables & Verification Criteria

### Milestone 1: Foundation & Core Scaffolding
- **Deliverables**:
  - Top-level `CMakeLists.txt` supporting auto-discovery of `CaverEngine` (`ENABLE_RECAVER=AUTO`).
  - C ABI declaration `include/caver_bridge/ReCaverAPI.h`.
  - Stub/Mock engine implementation for building without proprietary engine source.
  - CLI parser handling `--studio`, `--code-edit <path>`, and `--version`.
- **Verification Gate**:
  - Compiles with zero warnings on GCC 13+ / Clang 17+ on Linux and MSVC on Windows.
  - Executing `ruby --version` prints `Ruby Neo 1.0.0 (in.aevora.neo)`.

### Milestone 2: Native Viewport Container
- **Deliverables**:
  - `MainWindow` chassis with dockable splitters.
  - `ReCaverViewportContainer` using `QWidget::createWindowContainer()`.
  - Dedicated rendering tick loop pumping frames at native display refresh (120Hz/240Hz).
  - Mouse raycast and camera orbit/pan/zoom controls.
- **Verification Gate**:
  - Embedded viewport displays ReCaver 3D scene without GUI thread lockup.
  - Resizing the main window resizes the viewport smoothly without flickering or black frames.

### Milestone 3: QML Modern Panels & Index-FM
- **Deliverables**:
  - Embedded `QQuickWidget` docks for Scene Tree, Property Inspector, and Status Bar.
  - Ported `Index-FM` file manager with asynchronous thumbnail loading.
  - Unified theme manager with Aero Slate and Onyx Neon themes.
- **Verification Gate**:
  - Dragging an asset from Index-FM into the 3D viewport fires the placement raycast.
  - Theme changes update both Qt Widgets chassis and QML panels instantaneously.

### Milestone 4: Ruby CodeEdit (GPUI Subprocess)
- **Deliverables**:
  - Standalone Rust crate `src/codeedit/` utilizing `gpui`.
  - HarfBuzz text shaping with syntax parsing for GLSL and Lua.
  - Sister-file navigation bar for switching between companion shaders and scripts.
  - Local IPC server/client for hot-reload notifications.
- **Verification Gate**:
  - Double-clicking a `.frag` shader in Studio opens CodeEdit in < 50ms.
  - Pressing `Ctrl+S` in CodeEdit updates the shader inside the running ReCaver viewport in < 5ms.

### Milestone 5: Asset Pipeline & Zypher Gen 3
- **Deliverables**:
  - Dynamic inspector fields generated via `google::protobuf::Message` reflection.
  - `roller.cpp` Catmull-Rom spline evaluator with Bishop frame transport.
  - Procedural collision hull generation and mesh seam welding.
  - Blender 4.x Python live-link plugin (`rubyforge.py`).
- **Verification Gate**:
  - Spline extrusion matches original game terrain geometry without mesh twisting or inverted normals.
  - Blender live-link streams geometry changes directly into the active editing session.

### Milestone 6: Play-In-Editor (PIE) & Release Packaging
- **Deliverables**:
  - In-memory Protobuf state capture and restore.
  - Full game physics and hero controller simulation toggle ("Play" / "Pause" / "Stop").
  - Linux standalone `.AppImage` bundle and Windows standalone portable directory.
- **Verification Gate**:
  - Clicking "Play" allows controlling Hiro with keyboard/gamepad inside the editor.
  - Clicking "Stop" restores all entity positions and destruction states to pre-flight snapshot instantly.
