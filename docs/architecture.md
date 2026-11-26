# RubyGX editor architecture

## Build layout

| Preset | Build directory | Executable |
| --- | --- | --- |
| `editor` | `build/` | `build/bin/ruby_studio` |
| `legacy` | `build/legacy/` | `build/legacy/bin/ruby_legacy_studio` |

The CMake target is `ruby_studio` in both presets. All build products stay in the selected CMake binary directory. For custom configurations, choose a separate build directory with `cmake -S . -B <directory>` and use a fresh cache when changing compilers.

## Qt workspace and ReCaver

`src/ruby/editor/ruby_main_window.cpp` routes documents to the Qt workspace and creates a `RecaverViewport` for each native scene tab. `src/studio/recaver_viewport.cpp` wraps ReCaver's editor session in a `QOpenGLWidget`. ReCaver draws the scene, gizmos, and Dear ImGui controls inside that OpenGL context. Qt owns the document tabs, outliner, properties, and asset panels.

`cmake/ReCaverEditor.cmake` compiles the engine from the selected `CaverEngine` source checkout and links it into the RubyGX executable. It enables `RUBY_CAVER` for that engine build. `AEVORA_HAS_RECAVER` selects the native document path in the Qt shell.

Scene editing uses ReCaver's native document and simulation paths. RubyGX prepares a resource view for each scene from game and project assets. **Simulate** advances the embedded editor session. **Launch Game** starts a separate ReCaver executable with game-mode behavior.

## Scene components

Select a scene object in the viewport or the outliner, then open **Scene and Properties → Components**. **View → Scene Components** or **Ctrl+8** opens this panel directly. The tree shows authored values, extension tags, and inherited components from the active ReCaver scene. **Edit Scene Source** opens the FileRift document for authored edits.

## Source map

- `src/ruby/editor/` owns document routing, Qt workspace navigation, the native inspector, and FileRift source editing.
- `src/studio/` owns startup and project dialogs, project settings, and the Qt host for ReCaver.
- `src/ruby/viewport/` owns the legacy Qt viewport used for asset previews and the deprecated standalone scene editor.
- `src/tools/` contains asset formats, terrain generators, and conversion tools. The native viewport loads GLB and POD models through ReCaver.
- `src/ruby/docs/` contains in-editor reference material. `docs/archive/` contains historical proposals.

`Archive/` and `.trash/` hold older work. `reference_engine/` is reference material outside the application build. Local CMake products and generated packages are ignored.
