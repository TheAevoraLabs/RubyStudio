# Archived post-ReCaver Ruby Touch v1 snapshot

Moved here from `main` commit `539a926` (`rubytouch-baseline` Phase 1) before restoring the stable pre-ReCaver `SwordigoDesktop` (`59837920`) Ruby Touch baseline.

## Why archived
- `ruby_quick_viewport.{h,cpp}` had dropped from 9,105 -> 1,932 lines (`-7,173`), removing 44 `Q_INVOKABLE`s and 6 `Q_PROPERTY`s and leaving live dead QML calls in `InspectorPanel.qml` and `WaterMeshStudioPanel.qml`.
- `HomeView.qml` (`1,341 -> 258`), `SceneViewportView.qml` (`3,324 -> 2,749`), `SceneLoadingOverlay.qml` (`144 -> 55`), and `GuideReaderView.qml` (`268 -> 188`) had major regressions compared to `SwordigoDesktop`.
- `main_mobile.cpp` switched Qt Quick unconditionally to Vulkan before the ReCaver mobile viewport had parity with the legacy GLES viewport.

## Kept intentionally in main tree
- All 175 files identical to `SwordigoDesktop` `59837920`.
- `src/mobile/ruby_file_model.cpp`, `src/mobile/ruby_highlighter_bridge.cpp`, `src/mobile/scene_orientation.cpp` (upgraded to `ruby/editor/filerift_document.h` + atomic `QSaveFile` saves).
- `src/mobile/ruby_texture_provider.cpp` (atomic `QSaveFile` + bottom-up PVR v2 writer).
- `src/mobile/ruby_tools_bridge.{h,cpp}` + `src/mobile/qml/views/ToolsView.qml` (async `batchRunning` texture converter).
- `src/mobile/ruby_settings_bridge.cpp` (legacy GlossHook runtime plugin safely locked to `"none"`).
- `src/mobile/android_jni/log.{c,h}` (Android log helper used by `CMakeLists.txt`).
- `android/java/in/aevora/ruby/GameActivity.java`, `RubyActivity.java`, `lang/FileRiftLanguage.java`, `android/java/com/touchfoo/swordigo/Native.java`, `android/runner/runner_jni.c`, `android/build_android.sh` (hook-free ReCaver-compatible Android host).
