> Historical design notes. Use the [current architecture](../architecture.md) and [build instructions](../../README.md) for RubyGX today.

# 03 — Ruby CodeEdit: The GPUI High-Performance Subprocess

**Package Identifier**: `in.aevora.neo`  
**Internal Project**: RubyNeo  
**Public Identity**: Ruby / Ruby GX  
**Credit**: Quantum Creeper / Aevora Labs  

---

## 1. Overview & Motivation

Swordigo modding involves frequent editing of:
1. **GLSL Shaders** (`.vert`, `.frag`) for lighting, water, and post-processing FX.
2. **Lua Scripts** (`.lua`) for boss logic, cinematic sequences, and quest dialogues.
3. **Protobuf Text / JSON** (`.vld`, `.json`, `.toml`) for entity definitions and room properties.

In legacy workflows, modders either used slow external editors (like VS Code with heavy startup latencies) or clunky, embedded Qt `QTextEdit` widgets lacking syntax validation, AST parsing, and proper font ligatures.

**Ruby CodeEdit** provides an ultra-fast, dedicated code editing environment powered by **Rust** and **GPUI** (the GPU-accelerated UI framework developed by Zed Industries).

---

## 2. Process Architecture & CLI Invocation

Ruby CodeEdit is compiled as a companion component within the Ruby repository. When a user double-clicks any script or shader inside Ruby Studio, the studio spawns or communicates with the CodeEdit process:

```bash
# Invoked transparently by Ruby Studio or directly from the terminal:
ruby --code-edit /path/to/game/scripts/boss_corrupt_knight.lua --project-root /path/to/project
```

```
┌─────────────────────────────────────────────────────────────────────────┐
│                           RUBY STUDIO (Qt 6)                            │
│                                                                         │
│   User double-clicks "water_refract.frag" in Index-FM                   │
│                               │                                         │
│                               ▼                                         │
│   Checks if CodeEdit IPC socket is active:                              │
│   - If Active: Send IPC message: `{"op": "open_tab", "path": "..."}`    │
│   - If Inactive: Fork/Spawn `ruby --code-edit <path>`                   │
└───────────────────────────────┬─────────────────────────────────────────┘
                                │ Unix Domain Socket / Named Pipe
                                ▼
┌─────────────────────────────────────────────────────────────────────────┐
│                       RUBY CODEEDIT (Rust + GPUI)                       │
│                                                                         │
│   * Direct Vulkan/Wayland/Metal GPU Hardware Surface                    │
│   * Cold start: < 45 ms                                                 │
│   * Memory footprint: ~35 MB                                            │
│   * Sister-File Explorer Bar (horizontal or compact side-rail)          │
│   * Tree-sitter AST Syntax Engine (Lua, GLSL, Protobuf)                 │
│   * HarfBuzz font shaping with code ligatures                           │
│                                                                         │
│   [User presses Ctrl+S]:                                                │
│   1. File written to disk atomically.                                   │
│   2. IPC notification sent to Ruby Studio:                              │
│      `{"op": "file_saved", "path": "water_refract.frag"}`               │
│   3. Ruby Studio triggers `ReCaver_HotReloadShader()` (instant update!) │
└─────────────────────────────────────────────────────────────────────────┘
```

---

## 3. Why GPUI over Qt Widgets or egui for Text Editing?

| Capability | Qt Widgets (`QTextEdit`) | egui (`egui::TextEdit`) | GPUI (Zed Core) |
| :--- | :--- | :--- | :--- |
| **Rendering Model** | Software raster / QPainter | Immediate-mode redraw every frame | Hybrid Retained GPU Batches |
| **Frame Latency** | 16–33 ms (60Hz lock) | High GPU burn on large files | 8 ms (120Hz–240Hz native) |
| **Text Shaping** | Basic Qt font engine | Minimalist monospace | HarfBuzz with full ligatures |
| **AST Parsing** | Regex / Manual highlighter | Third-party / Slow | Built-in Tree-sitter integration |
| **Memory Footprint** | ~120 MB (Qt runtime) | ~25 MB | ~35 MB |
| **Startup Time** | ~400 ms | ~80 ms | < 45 ms |

---

## 4. The Sister-File Context Protocol

Unlike full IDEs (VS Code) that load deep hierarchical tree-views of entire drive partitions, Ruby CodeEdit focuses strictly on **sister files** within the context of the active editing task:

```
┌────────────────────────────────────────────────────────────────────────┐
│ Ruby CodeEdit - [water_refract.frag]                      [-] [口] [X] │
├────────────────────────────────────────────────────────────────────────┤
│ [SISTER FILES]  water_refract.vert | [water_refract.frag] | water.toml │
├────────────────────────────────────────────────────────────────────────┤
│ 1  #version 330 core                                                   │
│ 2  in vec2 v_TexCoord;                                                 │
│ 3  out vec4 FragColor;                                                 │
│ 4                                                                      │
│ 5  uniform sampler2D u_SceneTexture;                                   │
│ 6  uniform sampler2D u_NormalMap;                                      │
│ 7  uniform float u_Time;                                               │
│ 8                                                                      │
│ 9  void main() {                                                       │
│ 10     vec2 distortion = texture(u_NormalMap, v_TexCoord + u_Time).rg; │
│ 11     FragColor = texture(u_SceneTexture, v_TexCoord + distortion);   │
│ 12 }                                                                   │
├────────────────────────────────────────────────────────────────────────┤
│ UTF-8 | GLSL 330 | Line 10, Col 14 | Synced to ReCaver (0ms latency)  │
└────────────────────────────────────────────────────────────────────────┘
```

1. **Context Discovery**: When opened with a file path, CodeEdit inspects the parent directory and gathers all companion files matching relevant extensions (`.lua`, `.vert`, `.frag`, `.json`, `.vld`).
2. **Sister Switcher**: Modders can swap between related shaders and scripts with a single click or keyboard shortcut (`Alt+Left` / `Alt+Right`), eliminating file-picker hunting.
3. **Studio Synchronization**: Changing tabs in CodeEdit sends an IPC signal to Ruby Studio to highlight the corresponding asset in Index-FM.

---

## 5. IPC Protocol Specification (`ruby_ipc`)

Communication between Ruby Studio and Ruby CodeEdit uses a lightweight JSON-RPC over a local IPC socket:
- **Linux / macOS**: Unix Domain Socket (`/tmp/ruby_ipc_<user>.sock`)
- **Windows**: Named Pipe (`\\.\pipe\ruby_ipc_<user>`)

### Messages from Studio to CodeEdit:
```json
{
  "jsonrpc": "2.0",
  "method": "open_file",
  "params": {
    "file_path": "/home/user/mods/caver.water/shaders/water_refract.frag",
    "line": 10,
    "column": 1
  }
}
```

### Messages from CodeEdit to Studio:
```json
{
  "jsonrpc": "2.0",
  "method": "file_modified",
  "params": {
    "file_path": "/home/user/mods/caver.water/shaders/water_refract.frag",
    "saved": true,
    "content_hash": "a4f89c02"
  }
}
```

Upon receiving `file_modified` with `"saved": true`, Ruby Studio checks if the file is an active engine resource and immediately calls `ReCaver_HotReloadShader()` or `ReCaver_HotReloadScript()`. The change reflects in the 3D viewport in under 5 milliseconds without restarting the game or losing scene state.
