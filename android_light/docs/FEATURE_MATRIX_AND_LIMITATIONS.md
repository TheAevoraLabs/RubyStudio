# Feature Matrix, Reuse Breakdown & Known Limitations

## 1. Reused Native Components vs. Newly Implemented Code

### Reused Directly (Zero Qt Dependencies, Zero Upstream ReCaver ABI Edits)
- **ReCaver Core & Scene Runtime** (`CaverEngine/engine/caver/**`): Scene ownership, ECS, `ComponentFactory`, `DefaultComponents::RegisterAll()`, rendering context, materials, animations, particles, scripting, physics (Jolt mobile subset excluding `CaverJoltFullOnlyModules.txt` and `World3DSession.cpp`), and binary serialization.
- **Editor Services** (`CaverEngine/engine/caver/editor/`):
  - `EditorSession` — owns active scene, resource directory, simulation lifecycle, and camera.
  - `EditorViewportTouch` — touch picking, gizmo manipulation (Move/Rotate/Scale), multi-touch camera navigation, Vulkan & GLES1 render hooks, tap events, and `GameControlButton` routing.
  - `EditorMath` — viewport/gizmo math helpers.
  - `FileRift` & `FileRiftDescriptors.h` — schema-driven component inspection, `NewComponent`, field editing, Lua hook validation, bare source export/import/syntax checking, and unknown-field preservation.
- **Rendering & Media Dependencies**:
  - `VulkanBackend*` (`CaverAndroidVulkan.cmake`, Pro Vanilla primary backend) and direct EGL GLES 1.1 fallback.
  - `LuaJIT` (`CAVER_USE_LUAJIT`), full `Protobuf 2.3.0` reflection sources, `meshoptimizer`, `pugixml`, `etc1`, `pvrtools`, `dobby_caver`, `caver_detour`, and `libopenal-soft.so` (16 KiB-aligned binary reused from `RubyStudio/android/libs/arm64-v8a/`).
- **Visual Branding Reference Only**: Obsidian + Crimson color direction and icon vector motif inspired by `RubyStudio/android/res/values/colors.xml` and `res/ruby_icon.svg` (no QML, Qt C++, or legacy build infrastructure copied).

### Newly Implemented for Ruby Light (`RubyStudio/android_light/`)
- **Native Build & Shell** (`app/src/main/cpp/`):
  - Standalone `CMakeLists.txt` (16 KiB page alignment, `-static-libstdc++`, C++14 for `caver_objs`/`rubylight_shell` + C++17 for `jolt_objs`).
  - `rubylight/JsonUtil.h` — minimal JSON serializer helpers.
  - `rubylight/SceneOperations.{h,cpp}` — Qt-free mutations directly on `Caver::Proto::Scene` and `Caver::FileRift`.
  - `rubylight/RubyShellEngine.{h,cpp}` — dedicated render thread, command queue, Vulkan/EGL lifecycle & suspend/resume, idle wait policy, 48-entry document undo/redo stack, 500-entry ring-buffer logger, revision-stamped snapshots.
  - `rubylight/RubyLightJni.cpp` — mutex-guarded opaque `jlong` handle registry exposing 58 explicit JNI entry points.
- **Android / Kotlin / Jetpack Compose App** (`app/src/main/java/in/aevora/rubylight/`):
  - `MainActivity.kt` — edge-to-edge host, SAF launchers, lifecycle forwarding.
  - `nativebridge/RubyNativeBridge.kt` & `model/EditorModels.kt` — typed models and `org.json` parsers.
  - `data/ProjectRepository.kt` — `.rbp` creation, recent projects (`SharedPreferences`), SAF folder/resources import, ZIP import (zip-slip guarded) and export, asset scanning, bounded 16 MiB `LruCache` PNG thumbnail decoder.
  - `data/RubyShellController.kt` — handle lifecycle, revision-gated 120 ms polling off UI thread, 4.5 s debounced autosave, editor command dispatch.
  - `ui/theme/RubyTheme.kt`, `ui/components/{RecaverSurface,CommonWidgets}.kt`, `ui/screens/{ProjectHubScreen,EditorScreen,EditorPanels,EditorModals}.kt`.
- **Unit Tests**: `app/src/test/java/in/aevora/rubylight/ModelParsersTest.kt`.

## 2. Supported Functionality Matrix

| Area | Feature | Status | Notes |
| --- | --- | --- | --- |
| Project | Create blank project (ORG / 2.5D / 3D / 2D) | Implemented | Writes `.rbp` + `scenes/main.scene` |
| Project | Recent projects & reopen | Implemented | Persisted in `SharedPreferences` |
| Project | Import project folder / resources folder (SAF) | Implemented | `OpenDocumentTree` |
| Project | Import / export workspace ZIP (SAF) | Implemented | Zip-slip path validation on import |
| Scene | Browse & open `.scene`, create new blank scene | Implemented | Via Assets panel |
| Scene | Save & debounced autosave (4.5 s) | Implemented | Suppressed during simulation |
| Viewport | Embedded ReCaver `SurfaceView` + `ANativeWindow` | Implemented | Vulkan primary + EGL GLES 1.1 fallback |
| Viewport | Picking, Move/Rotate/Scale gizmos, multi-touch camera | Implemented | Delegated directly to `EditorViewportTouch` |
| Viewport | Frame Scene, Reset Camera, Game Camera toggle | Implemented | Real camera controls |
| Hierarchy | Search, visibility toggle, long-press context menu | Implemented | Focus / Rename / Duplicate / Hide / Delete |
| Hierarchy | Create primitives | Implemented | `Empty`, `SpawnPoint`, `Portal`, `PointLight`, `UtilityShape`, `ScriptTrigger` |
| Inspector | Numeric transform (`X`/`Y`/`Z`, `R`, `S`) | Implemented | Touch steppers + direct input |
| Inspector | Add / remove components & edit schema fields | Implemented | Preserves unknown protobuf fields |
| Inspector | Inline Lua hook editor (source validation / clear) | Implemented | Warns when hook is bytecode-only |
| FileRift | Export, syntax-check, and apply bare FileRift text | Implemented | Overflow menu → *FileRift Source…* |
| Assets | Search, category chips, 16 MiB `LruCache` PNG thumbnails | Implemented | Background decoding on `Dispatchers.IO` |
| Assets | Place `.pod`/`.glb` models & `.scl` library templates | Implemented | Adds to active scene via `SceneOperations` |
| Undo / Redo | Document-level undo/redo stack (48 entries) | Implemented | Combined with viewport undo/redo state |
| Playtest | Play / Pause / Stop live simulation in-viewport | Implemented | Touch pad maps `GameControlButton` 1–6 |
| Diagnostics | Live FPS, frame time, backend, surface size, log ring | Implemented | Filter by Info/Warn/Err, Copy, Clear |
| Console | Live Lua evaluation during simulation | Implemented | Executed inside ReCaver |
| Advanced GX | Node graph editor, terrain sculpt, particle designer | Deferred | Out of scope for compact mobile editor |
| Localization | Multi-language string resources | Deferred | English only |

## 3. Build & Verification Measurements (Measured on Build Host)

Environment: Linux x86_64 (4 vCPU, 15 GiB RAM), OpenJDK 21, AGP `8.7.3`, Kotlin `2.0.21`, NDK `27.3.13750724`, CMake `3.22.1`.

### Verified Passing Checks
- **Unit tests (`testDebugUnitTest`)**: `ModelParsersTest` — **4/4 passed** (`0` failures, `0` errors, `0` skipped, `0.118 s`).
- **Release APK** (`app/build/outputs/apk/release/app-release.apk`):
  - Size: **`16,943,883` bytes (16.2 MiB)** — R8 minified + resource shrunk + baseline profile compiled (`assets/dexopt/baseline.prof`, `baseline.profm`).
  - SHA-256: `b1a9695bd555ebef03f72403ef696c32dafaa5e2940f18ac657d3121a13a928c`.
  - Signing: **`apksigner verify` passed** (APK Signature Scheme v2, RSA-2048 **local test key** `CN=Ruby Light Test Key`).
  - Badging (`aapt2`): package `in.aevora.rubylight`, `minSdkVersion: 24`, `targetSdkVersion: 35`, `native-code: 'arm64-v8a'`, launcher `in.aevora.rubylight.MainActivity`.
  - 16 KiB alignment: `zipalign -c -P 16 -v 4` **passed**; all `PT_LOAD` segments in all 3 packaged `.so` files are `0x4000`-aligned.
- **Release APK Breakdown**:
  - `lib/arm64-v8a/librubylight.so`: **`15,517,840` bytes (14.8 MiB)** stripped, uncompressed; `SONAME librubylight.so`; **58** exported `RubyNativeBridge` JNI symbols; depends only on `libopenal-soft.so` + Android system libs (no `libc++_shared.so`).
  - `lib/arm64-v8a/libopenal-soft.so`: `285,624` bytes (279 KiB).
  - `lib/arm64-v8a/libandroidx.graphics.path.so`: `10,096` bytes (9.9 KiB).
  - `classes.dex` (single DEX): `2,035,480` bytes uncompressed / `987,132` bytes compressed.
  - `resources.arsc`: `89,216` bytes (87 KiB).
- **Debug APK** (`app/build/outputs/apk/debug/app-debug.apk`): **`40,307,123` bytes (38.4 MiB)**, SHA-256 `ccf507641d1d52b90a92a65c1528f68462c15be6190358cf884380008c9509f5`, `apksigner verify` passed.
- **Repository Isolation**: `git status --short android/ android_light/` confirms zero modifications to legacy `RubyStudio/android/`.

### Comparison vs. Legacy Qt/QML Android App (`RubyStudio/android/`)
- No prebuilt legacy Qt/QML APK was present in this repository, and the Qt/QML Android build was not compiled here (to avoid adding Qt Android SDK dependencies).
- For reference, the checked-in `RubyStudio/android/libs/arm64-v8a/` directory alone contains `13 MiB` of prebuilt native binaries (`libswordigo.so` 12 MiB + `libGlossHook.so` 309 KiB + `libopenal-soft.so` 279 KiB) **before** Qt/QML runtime libraries or Android wrapper code, whereas Ruby Light's entire signed release APK (engine + Vulkan + GLES1 + Jolt + LuaJIT + full Protobuf reflection + FileRift + Compose UI) is **16.2 MiB**.

## 4. Known Limitations & Untested Items

### Not Tested on Hardware (No Android Device or `/dev/kvm` Emulator in Build VM)
The following **must** be verified on a real `arm64-v8a` Android device before broader distribution:
- Launching the APK and cold-start latency / memory footprint.
- Vulkan swapchain creation, rendering fidelity, and automatic EGL GLES 1.1 fallback on devices without Vulkan 1.1+.
- Multi-touch picking, gizmo dragging, pinch/orbit camera navigation, and on-screen playtest buttons.
- Suspend/resume, `surfaceDestroyed`/`surfaceCreated`, orientation changes, and split-screen resizing.
- Opening existing Swordigo/Ruby GX projects, saving scenes, and reopening them in desktop Ruby GX.
- Sustained frame rate (FPS), frame pacing, and thermal/idle battery behavior.

### Functional Caveats
- **Inspector field cap**: Component cards display the first 24 schema fields inline to keep mobile scrolling snappy; additional fields remain intact and editable via *FileRift Source…*.
- **Signing key**: The built APKs are signed with a locally generated **test key** (`test-debug.jks`, gitignored). Do **not** publish these APKs as a production release.
- **ABI scope**: Only `arm64-v8a` is packaged (`armeabi-v7a` and `x86_64` are not built).
- **GLES 1.1 fallback**: Provides basic viewport rendering when Vulkan is unavailable; Vulkan is the primary target for full editor rendering features.
- **Standalone desktop LuaJIT/Dobby/CaverEngine changes**: Uncommitted edits already existed in `CaverEngine/` and desktop `RubyStudio/` from earlier Linux builds; Ruby Light itself lives strictly under `RubyStudio/android_light/`.
