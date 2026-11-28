# Start Game in Scene Plan (Ruby Touch Android)

## Overview

Ruby Touch separates the **ReCaver scene editor** (`libruby.so`) from the **live game runtime** (`libswordigo.so` + `libruby_runner.so`) across two isolated Android processes. Rather than relying on runtime `GlossHook` binary patching, "Play Scene in Game" now uses first-class `Caver::Mod::isRuby()` support built directly into `libswordigo.so`.

## Clean Process & Library Separation

| Component | Process | Activity | Native Libraries | Rendering / Purpose |
|---|---|---|---|---|
| **Ruby Studio Editor** | Main process (`in.aevora.ruby`) | `in.aevora.ruby.RubyActivity` (`QtActivity`) | `libruby.so` (Qt 6.6 + ReCaver editor with `CAVER_MOBILE_EDITOR=1` / `RUBY_CAVER=1`) | Qt Quick (`QQuickFramebufferObject`) bridged to an offscreen GLES 1.1 (`RenderingAPIGLES1`) EGLContext + FBO via `EGLImageKHR` (with `glReadPixels` fallback). Supports editing, gizmos, camera orbit/pan/zoom, and in-viewport Play/Pause/Stop simulation. |
| **Play Scene in Game** | Isolated `:game` process (`in.aevora.ruby:game`) | `in.aevora.ruby.GameActivity` | `libopenal-soft.so`, `libswordigo.so` (non-editor arm64-v8a CaverEngine build with `Caver::Mod::isRuby()`), `libruby_runner.so` | `GameView` (`GLSurfaceView`, GLES 1.1) + `GameRenderer` driving the full `libswordigo.so` runtime with first-class Ruby VFS/save/scene support and `ruby_runner` crash catching. |

Because `GameActivity` runs with `android:process=":game"` and terminates its process in `onDestroy()`, every "Play Scene in Game" launch starts with clean C++ static state, singletons, and EGL context without polluting `libruby.so`.

## How "Play Scene in Game" Works (Hook-Free `Caver::Mod::isRuby()`)

1. **Launch Intent**: `RubyActivity` / Qt launches `in.aevora.ruby.GameActivity` with `resource_dir` (the mod/workspace directory) and `boot_scene` (the scene basename without `.scene`, e.g., `level1`).
2. **Library Load Order** (`GameActivity.onCreate`):
   - `libopenal-soft.so`
   - `libswordigo.so` (non-editor arm64-v8a CaverEngine build)
   - `System.loadLibrary("ruby_runner")` (lightweight crash catcher providing `JNI_OnLoad` -> `runner_init_crasher()` and `setCrashLogPath`)
   - Note: `GlossHook` and runtime plugins (`libluajitcli.so`, `libswdbg.so`) are removed during the ReCaver migration.
3. **Direct JNI Configuration** (`GameActivity.onCreate`, before `Native.setupApplication()`):
   - `Native.setRubyMode(true)` enables `Caver::Mod::isRuby()` in `libswordigo.so` (and disables Google Game Services).
   - `Native.setRubyResourceDir(resourceDir)` sets the mod/workspace root used by `ResolveVFSPath(...)` (`<rubyDir>/<bare>`, `<rubyDir>/<rel>`, `<rubyDir>/resources/<bare>`, `<rubyDir>/assets/resources/<bare>`) and redirects `.gplayer` saves into `<rubyDir>/.ruby_saves/` so scene testing never overwrites real saves.
   - `Native.setRubyBootScene(bootScene)` stores the target scene name in `Caver::Mod::SetRubyBootScene(...)`.
4. **Booting the Scene** (`CaverShell::InitView()`):
   - During `onSurfaceCreated`, `Native.setupApplication()` allocates `CaverShell`.
   - On the first `onSurfaceChanged`, `Native.setApplicationViewSize(...)` invokes `CaverShell::InitView()`.
   - When `Caver::Mod::isRuby()` is true and `Caver::Mod::GetRubyBootScene()` is non-empty, `CaverShell::InitView()` sets `m_bootScene` to the requested scene (stripping any trailing `.scene`), appends `".scene"`, constructs a synthetic profile, and boots `GameViewController` directly into the requested scene without any binary hooks.

## Java Platform Contract (`com.touchfoo.swordigo.*`)

`libswordigo.so` (`NativeJNI.cpp`) binds to `com/touchfoo/swordigo/`:
- `Native.java`: All native entrypoints (`setupApplication`, `setApplicationViewSize`, `updateApplication`, `drawApplication`, `handleTouchEvent`, `setRubyMode`, `isRubyMode`, `setRubyResourceDir`, `setRubyBootScene`, etc.) plus Java-side platform callbacks (`copyToClipboard`, `openURL`, `quitApplication`, `getBooleanFromSP`, `getIntFromSP`, `saveBooleanInSP`, `saveIntInSP`, `enteredAge`, `knownAge`, `isAgeKnown`, `isAgeOfConsent`, `hasPrivacyConsent`, `isExplicitPrivacyConsent`, `receivedPrivacyConsent`, `withdrawPrivacyConsent`, `checkPromotion`, `getAnalyticsId`, `startReviewFlow`, `startTextInput`, `stopTextInput`, etc.).
- `MusicPlayer.java`, `Debug.java`, `GameTime.java`: Platform helper classes used directly by `libswordigo.so`.
