> Historical design notes. Use the [current architecture](../architecture.md) and [build instructions](../../README.md) for RubyGX today.

# 01 — Architecture Overview: The Purpose-Built Swordigo Game Engine

**Package Identifier**: `in.aevora.neo`  
**Internal Project**: RubyNeo  
**Public Identity**: Ruby GX (RubyNeo)  
**Credit**: Quantum Creeper / Aevora Labs  

---

## 1. Executive Summary: A True Game Engine, Not a Level Editor

Ruby GX is **not a simple level editor or toy markup viewer**. It is a **full-fledged game engine for Swordigo**, designed with the same workflow architecture as Unity or Godot, but purpose-built for Swordigo game creation, level authoring, shader remastering, and runtime modding.

In the pre-ReCaver era, `SwordigoDesktop` and legacy `Ruby GG` attempted to run a duplicate, fake 3D engine inside Qt Widgets (`viewport_3d_widget.cpp`, 372 KB). That entire legacy stack has been eliminated.

In Ruby GX:
1. **The Core Engine IS ReCaver**: Compiled directly in-tree via symlink (`src/caver -> /home/quantumcreeper/CaverEngine`) with `RUBY_CAVER=1` and `CAVER_BUILD_EDITOR=1`.
2. **Pure OpenGL 3.3 ReCaver Viewport**: The viewport is **not Qt's**. It is a native, hardware-unlocked (120Hz/240Hz) ReCaver OpenGL 3.3 surface container embedded into Qt via `QWidget::createWindowContainer(QWindow::fromWinId(...))`.
3. **Hardware-Accelerated QML Panels in Qt Widgets Chassis**: The outer window chassis, dock frames, splitters, and menus are Qt 6 Widgets (`RubyMainWindow`), while the inner panels (Index-FM, Property Inspector, Graphy Neo) are hardware-accelerated QML (`QQuickWidget`).
4. **Editor Fast Load Path & Frozen World**: When running under `RUBY_CAVER`, ReCaver skips the main menu and splash sequence, bypasses Hiro spawning, freezes world simulation (`dt = 0`), and activates freecam navigation.
5. **0ms Play-In-Editor (PIE)**: Unlocks instant in-engine playtesting using Touch Foo's native Protobuf scene serialization (`Scene::SaveToProtobufMessage` / `Scene::LoadFromProtobufMessage`).

```
┌───────────────────────────────────────────────────────────────────────────────────┐
│                           THE RUBY NEO SUITE TOPOLOGY                             │
├───────────────────────────────────────────────────────────────────────────────────┤
│                                                                                   │
│  [TIER 1: THE STUDIO CHASSIS]                                                     │
│  * Framework: Qt 6.6+ Widgets                                                     │
│  * Responsibilities: Multi-monitor window tearing, dockable layout splitters,      │
│    native OS menus, dialog lifecycle, and native viewport containment.           │
│                                                                                   │
│  [TIER 2: THE MODERN STUDIO PANELS]                                               │
│  * Framework: Qt Quick / QML (via QQuickWidget)                                   │
│  * Responsibilities: Index-FM Asset Browser, fluid property inspectors,          │
│    Graphy Neo visual node graphs, theme tokens, and capacitive touch adaptability.│
│                                                                                   │
│  [TIER 3: IN-VIEWPORT 3D ENGINE & TOOLS]                                          │
│  * Framework: Native CaverEngine Core + Dear ImGui + ImGuizmo                     │
│  * Responsibilities: 120Hz+ OpenGL 3.3 viewport, 3D translation/rotation gizmos, │
│    exact collision hulls, live shader rendering, and 0ms Play-In-Editor (PIE).    │
│                                                                                   │
│  [SATELLITE PROCESS: RUBY CODEEDIT]                                               │
│  * Framework: Rust + GPUI (Zed Core Technology)                                   │
│  * Responsibilities: Sub-50ms cold start code/shader editor, Tree-sitter AST      │
│    syntax, sister file navigation, and live ReCaver hot-reload via IPC.           │
│                                                                                   │
└───────────────────────────────────────────────────────────────────────────────────┘
```

---

## 2. Process Separation Model

Rather than trying to force every capability into a single bloated process with competing event loops, RubyNeo operates a **dual-process architecture** managed from a single unified binary:

```
                             [User Launches 'ruby']
                                       │
                         Parse CLI Arguments & Flags
                                       │
                      ┌────────────────┴────────────────┐
                      ▼                                 ▼
             No Flags / Default                Flag: --code-edit <file>
                      │                                 │
           [Process 1: Ruby Studio]          [Process 2: Ruby CodeEdit]
           * Qt 6 QApplication               * Rust GPUI Platform App
           * Native CaverEngine Loop         * Direct GPU Vulkan/Wayland
           * QML Asset & Inspector Docks     * Tree-sitter HarfBuzz Editor
                      │                                 │
                      └───────────┬─────────────────────┘
                                  │
                      [Local Unix Domain Socket / IPC Pipe]
                      * Shared workspace session
                      * Active document synchronization
                      * Instant <5ms shader & Lua hot-reload
```

### Why Dual-Process is Mandatory:
1. **Event Loop Isolation**: `QApplication::exec()` and GPUI's `App::run()` both demand ownership of the OS main thread to pump native window messages (Wayland, X11, Win32). Running them in separate processes eliminates thread starvation, context deadlocks, and event queue bottlenecks.
2. **Crash Resilience**: If a modder writes an infinite loop or triggers a complex AST parser crash in the script editor, the 3D scene and unsaved level layout in Ruby Studio remain completely untouched and safe.
3. **Decoupled Refresh Rates**: Ruby Studio runs its 3D viewport at the display's maximum refresh rate (120Hz/144Hz/240Hz), while Ruby CodeEdit renders frames purely on text/cursor state mutations, optimizing power and CPU usage.

---

## 3. Licensing & Repository Boundaries

The ecosystem strictly respects intellectual property and open-source boundaries:

```
┌────────────────────────────────────────────────────────────────────────┐
│                   PRIVATE: CaverEngine (ReCaver)                       │
│                   License: All Rights Reserved (ARR)                   │
│                   Access: Aevora Labs Internal Only                    │
│                                                                        │
│   * 100% native reconstructed game engine source code.                 │
│   * Shipped Game: Stripped, zero editor bloat (RUBY_CAVER=0).          │
│   * Editor Core: Exports ReCaverAPI & CaverEditor (RUBY_CAVER=1).     │
└───────────────────────────────────┬────────────────────────────────────┘
                                    │
                       Optional Build-Time Discovery
                                    │
                                    ▼
┌────────────────────────────────────────────────────────────────────────┐
│                   OPEN SOURCE: RubyNeo (in.aevora.neo)                 │
│                   License: GPLv3 Open Source                           │
│                   Access: Public Community & Modders                   │
│                                                                        │
│   * Qt 6 Widgets chassis, QML panels, Index-FM, Graphy Neo.            │
│   * Rust GPUI CodeEdit sub-process.                                    │
│   * FileRift Protobuf schemas and asset transcoders.                   │
│   * Compiles cleanly with or without CaverEngine:                      │
│     - With ReCaver: Lights up full native in-process 3D simulation.    │
│     - Without ReCaver: Fallback standalone preview mode.               │
└────────────────────────────────────────────────────────────────────────┘
```

### Build Matrix Contract (`CMakeLists.txt`):
```cmake
option(ENABLE_RECAVER "Auto-detect and link private ReCaver engine" AUTO)

find_path(RECAVER_SRC_DIR
    NAMES engine/caver/core/Caver.h
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/../CaverEngine"
          "$ENV{CAVER_ENGINE_PATH}"
)

if(RECAVER_SRC_DIR)
    message(STATUS "[AEVORA LABS] Native CaverEngine discovered at: ${RECAVER_SRC_DIR}")
    add_compile_definitions(AEVORA_HAS_RECAVER=1)
else()
    message(WARNING
        "\n===================================================================\n"
        "  [NOTICE] RECAVER UNDETECTED.\n"
        "  Building in standalone public mode.\n"
        "  Real-time native viewport simulation will use fallback preview.\n"
        "===================================================================\n"
    )
    add_compile_definitions(AEVORA_HAS_RECAVER=0)
endif()
```

---

## 4. Mobile (Ruby Touch) vs. Desktop (Ruby GG) Architectural Isolation

To guarantee that Ruby Touch remains ultra-responsive on Android mobile devices while Ruby GG provides maximum workstation power on desktop, the following rule is strictly enforced:

* **Ruby Touch (Android)**:
  - Entry point: `QGuiApplication` (strictly **zero** `QtWidgets`).
  - Viewport: Native QML hardware scenegraph (`QQuickItem`).
  - Input: Touch-first thumbsticks, gesture navigation, ray-plane touch projection.
  - Zero Dear ImGui, zero QtWidgets linked into the mobile APK.
* **Ruby GG (Desktop)**:
  - Entry point: `QApplication` with Qt Widgets chassis.
  - Viewport: Native CaverEngine OpenGL 3.3 surface embedded via `createWindowContainer`.
  - In-Viewport Tools: Dear ImGui + ImGuizmo 3D handles.
  - Scripting: Sub-process Ruby CodeEdit powered by GPUI.
