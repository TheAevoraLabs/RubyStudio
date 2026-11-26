> Historical design notes. Use the [current architecture](../architecture.md) and [build instructions](../../README.md) for RubyGX today.

# 08 — Doriax Reference Engine Analysis & Reusable Components

**Package Identifier**: `in.aevora.neo`  
**Internal Project**: RubyNeo  
**Public Identity**: Ruby GX (RubyNeo)  
**Credit**: Quantum Creeper / Aevora Labs  
**Reference Source**: `reference_engine/doriax-main` (License: MIT)

---

## 1. Overview & License Compatibility

`doriax-main` is a lightweight, open-source C++ game engine with an editor for 2D and 3D scenes. Because it is licensed under the **MIT License**, its components, algorithms, and architectural patterns can be reused and adapted freely within Ruby GX.

Doriax solves many of the same problems required for Ruby GX’s game engine workflow:
- Component-based property inspection via dynamic reflection.
- Spatial hierarchy scene trees with drag-and-drop parenting.
- 3D viewport freecam and orbital camera manipulation with ImGuizmo integration.
- Spline and terrain sculpting brushes.
- Keyframe animation timeline tracks and dopesheets.
- Visual node graph execution.

---

## 2. Reusable Subsystems & Comparative Architecture

| Doriax Subsystem | File Path in `doriax-main` | How it maps to Ruby GX |
| :--- | :--- | :--- |
| **Component Inspector** | `editor/window/Properties.cpp` (739 KB) | Clean UI patterns for inspecting entity transforms, mesh renderers, colliders, lights, audio sources, and script bindings. Can be mapped directly to ReCaver components. |
| **Scene Hierarchy Tree** | `editor/window/Structure.cpp` (124 KB) | Entity tree display with search filtering, visibility toggles, group parenting, and prefab instantiation. |
| **Viewport Camera & Gizmos** | `editor/window/SceneWindow.cpp` (142 KB) | Freecam navigation (WASD + mouse look), orbit around selection, focus bounding box (`F` key), and ImGuizmo integration for 3D translation/rotation/scale. |
| **Terrain Sculpting** | `editor/window/TerrainEditWindow.cpp` (166 KB) | Heightmap and vertex brush editing algorithms that complement Zypher Gen 3 (`roller.cpp`). |
| **Animation Track Timeline** | `editor/window/AnimationWindow.cpp` (135 KB) | Keyframe timeline, curve editor, and dopesheet for animating sword swing arcs, platform movements, and boss sequences. |
| **Visual Node Graph** | `editor/window/GraphEditorWindow.cpp` (102 KB) | Node canvas ergonomics, bezier connection lines, pin types, and serialization to complement Graphy Neo. |
| **Asset Catalog** | `editor/Catalog.cpp` (321 KB) | Fast asynchronous thumbnail generation and drag-and-drop into the 3D viewport. |

---

## 3. Integration Guidelines for Ruby GX

1. **ReCaver Owns the Context**:
   Unlike Doriax which manages its own standalone rendering backend, Ruby GX's 3D viewport is **owned strictly by ReCaver**. Doriax's UI math (raycasting, picking, camera orbit matrices) can be adapted, but rendering stays in ReCaver's OpenGL 3.3 pipeline.
2. **QML Scenegraph for Panels**:
   While Doriax uses ImGui for both its viewport overlays and its dock windows, Ruby GX separates concerns:
   - **In-Viewport Overlays**: ReCaver native OpenGL 3 + Dear ImGui / ImGuizmo.
   - **Outer Chassis**: Qt 6 Widgets (`RubyMainWindow`).
   - **Dock Panels**: Hardware-accelerated Qt Quick / QML (`QQuickWidget`).
3. **Protobuf Synergy**:
   Doriax serializes to custom stream formats (`Stream.cpp`); Ruby GX maps entity properties directly to Touch Foo's recovered Protobuf schemas (`Scene.proto`, `ObjectTemplate.proto`).
