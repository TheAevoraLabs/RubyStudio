# Ruby Light Architecture

Ruby Light embeds ReCaver directly inside a lightweight Android-native host (`RubyShell`) while keeping Jetpack Compose strictly as the presentation, lifecycle, and input layer.

## Layer Overview

```
┌────────────────────────────────────────────────────────────────┐
│ Jetpack Compose UI (Kotlin, Material 3 primitives + RubyTheme) │
│   ProjectHubScreen · EditorScreen · Hierarchy / Inspector /    │
│   Assets / Console panels · EditorModals · RecaverSurface      │
└──────────────────────────┬─────────────────────────────────────┘
                           │ StateFlow snapshots / commands
┌──────────────────────────▼─────────────────────────────────────┐
│ RubyShellController & ProjectRepository (Kotlin)               │
│   • Opaque Long handle lifecycle & pause/resume                │
│   • Revision-gated 120 ms polling on Dispatchers.IO / Default  │
│   • 4.5 s debounced autosave (disabled during simulation)      │
│   • SAF folder/resource/ZIP import & export (zip-slip guarded) │
│   • Bounded 16 MiB LruCache PNG thumbnail decoder              │
└──────────────────────────┬─────────────────────────────────────┘
                           │ Explicit JNI (RubyNativeBridge)
┌──────────────────────────▼─────────────────────────────────────┐
│ RubyLightJni.cpp (handle registry map: jlong -> unique_ptr)    │
│   • Validates handles under mutex; zero raw pointers exported  │
└──────────────────────────┬─────────────────────────────────────┘
                           │
┌──────────────────────────▼─────────────────────────────────────┐
│ RubyShellEngine (C++14, dedicated render std::thread)          │
│   • Command queue + condition_variable idle policy             │
│   • Owns Caver::Editor::EditorSession & EditorViewportTouch    │
│   • Direct ANativeWindow Vulkan primary + EGL GLES1 fallback   │
│   • Document-level undo/redo stack (48 snapshots)              │
│   • 500-entry ring-buffer log + FPS / frameMs telemetry        │
│   • Revision-stamped JSON snapshots (stateRev, sceneRev)       │
├────────────────────────────────────────────────────────────────┤
│ SceneOperations (Qt-free C++14)                                │
│   • Direct mutations on Caver::Proto::Scene (Protobuf 2.3.0)   │
│   • Preserves unknown fields & unsupported components verbatim │
│   • Caver::FileRift schema inspection, field edits, Lua hooks  │
│   • Bare FileRift export / import / syntax check               │
│   • .scl ObjectLibrary template listing & import management    │
├────────────────────────────────────────────────────────────────┤
│ Embedded ReCaver Engine (from CaverEngine/)                    │
│   • Scene / ECS / ComponentFactory / DefaultComponents         │
│   • VulkanBackend (Pro Vanilla) & GLES1 RenderingContext       │
│   • Jolt Physics (mobile subset) · LuaJIT · OpenAL Soft        │
│   • Full Protobuf 2.3.0 reflection · meshoptimizer · pugixml   │
└────────────────────────────────────────────────────────────────┘
```

## Key Architectural Decisions

### 1. Embedded Engine (No Parallel Scene Graph)
ReCaver is compiled into `librubylight.so` (`arm64-v8a`, `-static-libstdc++`, 16 KiB ELF page alignment) with `RUBY_CAVER=1`, `CAVER_MOBILE_EDITOR=1`, `CAVER_VULKAN=1`, `CAVER_USE_LUAJIT`, and `CAVER_MOD_SUPPORT`. All rendering, scene loading, picking, gizmo manipulation, physics simulation, Lua scripting, and binary serialization execute directly on ReCaver's real runtime objects.

### 2. Decoupled Native Render Thread & Idle Policy
`RubyShellEngine::RenderLoop()` runs on a dedicated `std::thread`, completely independent of Compose recomposition:
- Commands from Kotlin are pushed to a mutex-guarded queue and executed on the render thread.
- When no commands are queued, no window transition is pending, and neither `NeedsContinuousRendering()` nor `IsPlaying()` is active, the thread waits via `cv_.wait_for` (`250 ms` foreground idle, `500 ms` paused/backgrounded) and wakes immediately on input, resize, or command submission.
- On `surfaceDestroyed` or `onPause`, Vulkan waits idle and suspends the swapchain (`VulkanBackendSuspendSurface`), preserving the active scene document in memory for restoration on resume.

### 3. Revision-Gated Snapshot Sync
Rather than streaming scene hierarchies across JNI every frame:
- `RubyShellEngine` increments `stateRev_` on state/selection/FPS/dirty changes and `sceneRev_` only when serialized scene bytes change.
- `RubyShellController` polls `nativeGetStateJson` every `120 ms` (or `600 ms` when paused) on `Dispatchers.IO`.
- Full object lists (`nativeGetObjectsJson`) and scene metadata are fetched only when `sceneRev` advances.
- Component schemas (`nativeGetComponentsJson`) are fetched only when `selection` or `sceneRev` changes.

### 4. Serialization Compatibility
`SceneOperations` operates directly on `Caver::Proto::Scene` and `Caver::FileRift`:
- Mutating an object or component preserves unknown protobuf fields and unsupported extensions verbatim (no lossy Kotlin re-serialization).
- Protobuf 2.3.0 compatibility is maintained (order-preserving `SwapElements` + `RemoveLast` for deletions instead of unavailable `DeleteSubrange`).
- C++14 standard is used for `caver_objs` and `rubylight_shell` with `-DBOOST_NO_AUTO_PTR` to match `CaverEngine`'s Boost 1.42 headers, while `jolt_objs` compiles as C++17.

### 5. Native Packaging & ABI Safety
- Single shipped ABI: `arm64-v8a`.
- `useLegacyPackaging = false` ensures uncompressed, 16 KiB zip-aligned `.so` loading on Android 15+ devices.
- `-U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0` matches `CaverEngine/android/` to prevent `__strchr_chk` aborts on Lua flexible array members.
- `librubylight.so` links `-static-libstdc++` and depends only on `libopenal-soft.so` plus Android system libraries (`liblog`, `libandroid`, `libmediandk`, `libEGL`, `libGLESv1_CM`, `libGLESv2`, `libz`, `libOpenSLES`, `libdl`, `libm`, `libc`) — no `libc++_shared.so`.
- `MainActivity` declares `android:configChanges` covering orientation, screen size, layout, keyboard, UI mode, and density so the native engine and loaded scene survive rotation and keyboard changes without unnecessary recreation.
