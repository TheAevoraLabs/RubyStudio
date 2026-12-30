# Ruby Light (`in.aevora.rubylight`)

Native Android edition of **Ruby Studio**, built with **Kotlin**, **Jetpack Compose**, minimal Material 3 primitives, and **ReCaver** embedded directly in-process via C++14/17 and a handle-validated JNI bridge.

This is a clean, independent rewrite located at `RubyStudio/android_light/`. It does **not** depend on, modify, or replace the legacy Qt/QML Android app in `RubyStudio/android/` or the desktop Ruby GX build.

## Key Characteristics

- **Embedded ReCaver Runtime**: Compiles ReCaver directly from `CaverEngine/` into `librubylight.so` (`arm64-v8a`, 16 KiB ELF page alignment, `-static-libstdc++`), running `EditorSession`, `EditorViewportTouch`, `FileRift`, Jolt Physics, LuaJIT, and full Protobuf 2.3.0 reflection inside the app process.
- **Native Viewport (`SurfaceView` + `ANativeWindow`)**: Primary **Vulkan** backend (`VulkanBackend*`) with automatic **OpenGL ES 1.1 (EGL)** fallback. Rendering runs on a dedicated native thread completely decoupled from Compose recomposition.
- **Handle-Validated JNI Bridge**: `RubyNativeBridge` passes an opaque `Long` handle validated against an internal registry map—no raw C++ pointers leak into Kotlin.
- **Zero Heavy Frameworks**: No Qt/QML, no Flutter/WebView, no Dear ImGui primary UI, no Hilt/Dagger/Koin.
- **Mobile-First Ruby Identity**: Obsidian (`#0F121A` / `#151924`) + Crimson (`#E63946`) theme with collapsible panels, adaptive portrait/landscape/tablet layouts, floating gizmo bar, touch numeric steppers, long-press context menus, and playtest touch controls (`GameControlButton` 1–6).

## Requirements

- Android SDK (`compileSdk = 35`, `minSdk = 24`, `targetSdk = 35`)
- Android NDK `27.3.13750724` (r27d)
- CMake `3.22.1`
- JDK 17+ (built with OpenJDK 21)
- Sibling checkout of `CaverEngine/` at `../../CaverEngine` (or override via `-PcaverEnginePath=/path/to/CaverEngine` or `CAVER_ENGINE_PATH`).

## Configuration & Test-Key Signing

1. Ensure `local.properties` points to your SDK:
   ```properties
   sdk.dir=/opt/android-sdk
   ```
2. Optional test-key signing (used for local installs; **not** a production release key):
   ```properties
   # keystore.properties
   storeFile=test-debug.jks
   storePassword=<password>
   keyAlias=rubylight_test
   keyPassword=<password>
   ```
   Generate a local test keystore with:
   ```bash
   keytool -genkeypair -v -keystore test-debug.jks -storetype PKCS12 \
     -keyalg RSA -keysize 2048 -validity 3650 -alias rubylight_test
   ```
   If `keystore.properties` is absent, Gradle falls back to the default Android debug signing config.

## Build & Test

From `RubyStudio/android_light/`:

```bash
# Run JVM unit tests (ModelParsers)
./gradlew testDebugUnitTest

# Build debug APK (in.aevora.rubylight.dev)
./gradlew assembleDebug

# Build R8-minified, resource-shrunk release APK (in.aevora.rubylight)
./gradlew assembleRelease

# Override CaverEngine location if not a sibling checkout
./gradlew assembleRelease -PcaverEnginePath=/path/to/CaverEngine
```

Outputs:
- Debug APK: `app/build/outputs/apk/debug/app-debug.apk`
- Release APK: `app/build/outputs/apk/release/app-release.apk`

## Basic Usage

1. **Project Hub**:
   - Tap **+ New** to create a blank project (`.rbp` + `scenes/main.scene` in ORG, 2.5D, 3D, or 2D mode).
   - Tap **Open Folder** or **Import ZIP** (SAF) to import an existing Ruby/ReCaver project workspace.
   - Tap **Resources** (SAF) to link your game assets folder (textures, models, `.scl` libraries, audio).
2. **Scene Editing**:
   - **Viewport**: One-finger pick/manipulate, multi-touch camera navigation, double-tap to focus. Floating chips switch Move / Rotate / Scale gizmos, Frame Scene, and Game Camera.
   - **Scene (Hierarchy)**: Search entities, toggle visibility (`VIS`/`OFF`), add primitives (`Empty`, `SpawnPoint`, `Portal`, `PointLight`, `UtilityShape`, `ScriptTrigger`), and long-press for Focus / Rename / Duplicate / Hide / Delete.
   - **Inspector**: Edit numeric transform (`X`/`Y`/`Z`, `Rot`, `Scale`) with steppers or direct input, add/remove components via `FileRift::NewComponent`, edit schema-driven fields (preserving unknown protobuf fields), and edit/clear Lua hooks.
   - **Assets**: Browse project and linked resource files with search and bounded 16 MiB `LruCache` PNG thumbnails, open/create `.scene` files, place `.pod`/`.glb` models, and inspect/place `.scl` library templates.
   - **Console**: View native engine logs, scene metadata, and execute Lua commands directly inside ReCaver.
   - **FileRift Source**: Overflow menu → *FileRift Source…* to inspect, syntax-check, and apply bare FileRift scene text.
3. **Playtest**: Tap **▶** in the top bar to simulate the scene live in-viewport with touch buttons (`◀`, `▶`, `USE`, `MAG`, `ATK`, `JMP`). Tap **❚❚** to pause or **■** to stop.

## Documentation

- [Architecture](docs/ARCHITECTURE.md)
- [Feature Matrix, Reuse Breakdown & Limitations](docs/FEATURE_MATRIX_AND_LIMITATIONS.md)
