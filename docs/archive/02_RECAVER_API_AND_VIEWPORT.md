> Historical design notes. Use the [current architecture](../architecture.md) and [build instructions](../../README.md) for RubyGX today.

# 02 — ReCaver API & Native Viewport Architecture

**Package Identifier**: `in.aevora.neo`  
**Internal Project**: RubyNeo  
**Public Identity**: Ruby / Ruby GX  
**Credit**: Quantum Creeper / Aevora Labs  

---

## 1. Overview & Architectural Shift

In legacy Ruby GG (Era 1 and 2), the level editor attempted to recreate Touch Foo's rendering pipeline from scratch inside a 372 KB Qt widget (`viewport_3d_widget.cpp`). This caused massive technical debt:
- Duplicate GLSL shaders and uniforms that drifted out of sync with the game engine.
- Reinvented raycasting, camera projection, and bounding box maths.
- Inability to preview actual game physics, triggers, particle systems, or character movement.
- Terrible frame pacing and UI starvation caused by Qt's `QOpenGLWidget::paintGL()` hijacking the GUI thread.

**RubyNeo replaces this entire duplicate stack with direct ReCaver engine embedding.**
When running in Ruby Studio, the editor viewport is a native OS window container created by ReCaver's OpenGL 3.3/Vulkan context, embedded seamlessly into Qt's layout chassis via `QWidget::createWindowContainer()`.

---

## 2. The ReCaver C ABI Contract (`ReCaverAPI.h`)

To ensure clean decoupling between the private engine core (`CaverEngine`) and the studio shell (`RubyNeo`), all editor interactions pass through a stable C-compatible ABI. This prevents C++ ABI incompatibilities (compiler versions, stdlib differences) and enables clean dynamic loading (`dlopen`/`LoadLibrary`).

```c
#ifndef RECAVER_API_H
#define RECAVER_API_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32)
  #ifdef RECAVER_BUILD_EXPORT
    #define RECAVER_API __declspec(dllexport)
  #else
    #define RECAVER_API __declspec(dllimport)
  #endif
#else
  #define RECAVER_API __attribute__((visibility("default")))
#endif

/* --- Core Initialization & Window Lifecycle --- */

typedef struct ReCaverWindowDesc {
    void* native_window_handle;  /* HWND (Win32), Window (X11), or wl_surface* (Wayland) */
    void* native_display_handle; /* NULL on Win32, Display* on X11, wl_display* on Wayland */
    uint32_t width;
    uint32_t height;
    float device_pixel_ratio;
    bool enable_vsync;
    bool headless;
} ReCaverWindowDesc;

typedef struct ReCaverContext* ReCaverContextHandle;

RECAVER_API ReCaverContextHandle ReCaver_CreateContext(const ReCaverWindowDesc* desc);
RECAVER_API void ReCaver_DestroyContext(ReCaverContextHandle ctx);
RECAVER_API void ReCaver_Resize(ReCaverContextHandle ctx, uint32_t width, uint32_t height, float dpr);
RECAVER_API void ReCaver_Tick(ReCaverContextHandle ctx, float delta_time);
RECAVER_API void ReCaver_Render(ReCaverContextHandle ctx);

/* --- Scene & Level Management --- */

RECAVER_API bool ReCaver_OpenScene(ReCaverContextHandle ctx, const char* scene_vld_path);
RECAVER_API bool ReCaver_SaveScene(ReCaverContextHandle ctx, const char* output_vld_path);
RECAVER_API void ReCaver_CloseScene(ReCaverContextHandle ctx);

/* --- Play-In-Editor (PIE) & Simulation State --- */

typedef enum ReCaverSimMode {
    RECAVER_SIM_PAUSED   = 0,
    RECAVER_SIM_STEPPING = 1,
    RECAVER_SIM_RUNNING  = 2
} ReCaverSimMode;

RECAVER_API void ReCaver_SetSimulationMode(ReCaverContextHandle ctx, ReCaverSimMode mode);
RECAVER_API ReCaverSimMode ReCaver_GetSimulationMode(ReCaverContextHandle ctx);
RECAVER_API void ReCaver_StepSimulation(ReCaverContextHandle ctx, float fixed_dt);

/* Snapshots for instantaneous PIE reset (zero disk I/O) */
RECAVER_API void* ReCaver_CaptureSceneSnapshot(ReCaverContextHandle ctx, size_t* out_bytes);
RECAVER_API bool  ReCaver_RestoreSceneSnapshot(ReCaverContextHandle ctx, const void* buffer, size_t bytes);
RECAVER_API void  ReCaver_FreeSceneSnapshot(void* buffer);

/* --- Entity Selection & Mutation --- */

typedef uint32_t ReCaverEntityId;
#define RECAVER_INVALID_ENTITY 0xFFFFFFFF

typedef struct ReCaverVec3 { float x, y, z; } ReCaverVec3;
typedef struct ReCaverQuat { float x, y, z, w; } ReCaverQuat;
typedef struct ReCaverTransform {
    ReCaverVec3 position;
    ReCaverQuat rotation;
    ReCaverVec3 scale;
} ReCaverTransform;

RECAVER_API ReCaverEntityId ReCaver_RaycastEntity(ReCaverContextHandle ctx, float screen_x, float screen_y);
RECAVER_API bool ReCaver_GetEntityTransform(ReCaverContextHandle ctx, ReCaverEntityId id, ReCaverTransform* out_xform);
RECAVER_API bool ReCaver_SetEntityTransform(ReCaverContextHandle ctx, ReCaverEntityId id, const ReCaverTransform* in_xform);

/* --- Live Shader & Script Hot-Reload --- */

RECAVER_API bool ReCaver_HotReloadShader(ReCaverContextHandle ctx, const char* shader_name, const char* source_code);
RECAVER_API bool ReCaver_HotReloadScript(ReCaverContextHandle ctx, const char* script_path);

#ifdef __cplusplus
}
#endif

#endif /* RECAVER_API_H */
```

---

## 3. Viewport Embedding Model: Zero Event Loop Contention

### The Flaw of `QOpenGLWidget` (Legacy Era 2)
In legacy Qt applications, embedding 3D engines using `QOpenGLWidget` forces the 3D rendering loop onto the Qt GUI event thread. Whenever the Qt event loop blocks (e.g., resizing docks, showing native file dialogues, compiling scripts), the 3D engine freezes. Furthermore, Qt manages the swapchain, stripping 120Hz/240Hz unlocked rendering capabilities.

### The RubyNeo Solution: Native Container Subview
```
┌─────────────────────────────────────────────────────────────┐
│ Qt 6.6+ MainWindow (QMainWindow / Chassis)                 │
│                                                             │
│   ┌────────────────────┐   ┌────────────────────────────┐   │
│   │ QDockWidget (QML)  │   │ QWidget Container          │   │
│   │ Scene Tree & Props │   │ (createWindowContainer)    │   │
│   │                    │   │   ┌──────────────────────┐ │   │
│   │                    │   │   │ ReCaver Native Window│ │   │
│   │                    │   │   │ * Dedicated GL/VK ctx│ │   │
│   │                    │   │   │ * Independent thread │ │   │
│   │                    │   │   │ * 120-240 FPS swap   │ │   │
│   │                    │   │   │ * ImGui Overlay      │ │   │
│   │                    │   │   └──────────────────────┘ │   │
│   └────────────────────┘   └────────────────────────────┘   │
└─────────────────────────────────────────────────────────────┘
```

1. **Window Creation**:
   ReCaver creates a native sub-window using OS primitives (`SDL_CreateWindowFrom` or direct X11 `XCreateWindow` / Win32 `CreateWindowEx`).
2. **Container Binding**:
   Qt creates a `QWindow` wrapper from the native handle via `QWindow::fromWinId((WId)nativeHandle)` and hosts it in the layout using:
   ```cpp
   QWidget* container = QWidget::createWindowContainer(recaverWindow, parentWidget);
   container->setFocusPolicy(Qt::StrongFocus);
   ```
3. **Thread Decoupling**:
   ReCaver ticks and renders on a dedicated engine worker thread. The Qt GUI thread only sends input events, resize notifications, and API RPC calls. This guarantees 100% smooth 120Hz/240Hz rendering even during heavy UI interaction.

---

## 4. In-Viewport UI: Dear ImGui + ImGuizmo

Rather than rendering complex 3D manipulators, transformation gizmos, and wireframes through Qt overlays, all in-viewport tools run **directly inside ReCaver's rendering context** using Dear ImGui and ImGuizmo.

### Build Guarding in CaverEngine:
```cpp
#ifdef RUBY_CAVER
#include <imgui.h>
#include <ImGuizmo.h>

void RenderEditorViewportOverlays(Scene* scene, Camera* cam, Entity* selectedEntity) {
    ImGuizmo::BeginFrame();
    ImGuizmo::SetRect(0, 0, cam->viewportWidth, cam->viewportHeight);

    if (selectedEntity) {
        Matrix4 view = cam->GetViewMatrix();
        Matrix4 proj = cam->GetProjectionMatrix();
        Matrix4 model = selectedEntity->GetWorldTransform();

        if (ImGuizmo::Manipulate(view.data(), proj.data(), 
                                 s_CurrentGizmoOperation, 
                                 s_CurrentGizmoMode, 
                                 model.data())) {
            selectedEntity->SetWorldTransform(model);
        }
    }

    // Render debug physics shapes & trigger volumes
    DrawPhysicsWireframes(scene->GetPhysicsWorld());
}
#endif
```

---

## 5. Play-In-Editor (PIE) Architecture

One of the greatest limitations of legacy level editors is the inability to test levels without packaging an APK or restarting the application. 

RubyNeo introduces instantaneous **0ms Play-In-Editor**:
1. **Pre-Flight Snapshot**:
   When the user clicks "Play", `ReCaver_CaptureSceneSnapshot()` serializes the active scene's in-memory Protobuf state into a RAM buffer (~500 KB, takes < 2ms).
2. **Simulation Unleashed**:
   The engine flips `ReCaverSimMode` to `RECAVER_SIM_RUNNING`. Caver's physics engine (`Box2D`), character controller (`Player`), and script triggers wake up and execute full gameplay logic.
3. **Instant Revert**:
   When the user clicks "Stop", `ReCaver_RestoreSceneSnapshot()` replaces the mutated live entities with the pre-flight buffer. The scene returns to the exact editing state instantly, with zero disk I/O.
