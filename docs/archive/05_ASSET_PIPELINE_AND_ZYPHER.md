> Historical design notes. Use the [current architecture](../architecture.md) and [build instructions](../../README.md) for RubyGX today.

# 05 — Asset Pipeline, Protobuf Reflection & Zypher Gen 3

**Package Identifier**: `in.aevora.neo`  
**Internal Project**: RubyNeo  
**Public Identity**: Ruby / Ruby GX  
**Credit**: Quantum Creeper / Aevora Labs  

---

## 1. Overview & Retirement of Legacy Transcoders

In early versions of the Swordigo toolchain, asset transcoding was handled by fragmented scripts and brittle binary parsers (such as legacy `filerift.cpp` and ad-hoc Python converters). These parsers frequently desynced from actual engine data structures, leading to corrupted `.vld` level files, misaligned collision hulls, and untextured models.

RubyNeo establishes a clean, modernized pipeline anchored by:
1. **Official Protobuf Schemas with Reflection**: Pure `.proto` contracts compiled with `protoc`.
2. **Zypher Gen 3 (`roller.cpp`)**: Procedural spline extrusion and terrain generation using continuous Catmull-Rom curves and Bishop rotation-minimizing frames.
3. **Rubyforge Live-Link**: Direct Blender 4.x synchronization with zero intermediate format friction.

---

## 2. Protobuf Reflection Pipeline

Level maps (`.vld`), world state (`.dat`), and entity definitions are defined strictly through Protocol Buffers:

```protobuf
// caver/schema/Level.proto
syntax = "proto3";
package caver.schema;

message Vector3 {
    float x = 1;
    float y = 2;
    float z = 3;
}

message Quaternion {
    float x = 1;
    float y = 2;
    float z = 3;
    float w = 4;
}

message EntityDescriptor {
    uint32 id = 1;
    string type_name = 2;
    Vector3 position = 3;
    Quaternion rotation = 4;
    Vector3 scale = 5;
    map<string, string> properties = 6;
}

message LevelData {
    string level_id = 1;
    uint32 version = 2;
    repeated EntityDescriptor entities = 3;
    repeated bytes procedural_geometry = 4;
}
```

### Dynamic Inspector via Reflection:
RubyNeo's QML Property Inspector does not hardcode field names. Instead, it queries the `google::protobuf::Message::GetReflection()` descriptor. 
- When a new field is added to the engine's `.proto` schemas, the Ruby inspector automatically generates the corresponding UI input fields (spinboxes, textfields, toggles) without requiring code modifications.

---

## 3. Zypher Gen 3 Procedural Engine (`roller.cpp`)

Touch Foo constructed Swordigo's curved terrain, cave pathways, and suspension bridges using dynamic spline extrusions. In RubyNeo, this capability is formalized as **Zypher Gen 3**:

```
      P0                P1                       P2
       ●─────────────────●───────────────────────●
      Control        Catmull-Rom Spline         Control
      Point          Tension: α = 0.5           Point
                            │
               Apply Bishop Framing
             (Rotation Minimizing Frames)
                            │
               Extrude Cross-Section Polygon
               (Smooth normals + welded seams)
                            │
               Auto-UV Unwrapping & Physics Bounds
```

### Mathematical Formulation:
1. **Catmull-Rom Spline Evaluation**:
   Given control points $P_{i-1}, P_i, P_{i+1}, P_{i+2}$, intermediate points are calculated with centripetal parameterization ($\alpha = 0.5$) to prevent cusps and self-intersections.
2. **Bishop Frame Transport (RMF)**:
   To prevent twisting along 3D spatial curves, standard Frenet-Serret frames are discarded in favor of **Rotation-Minimizing Frames (Bishop Frames)**:
   $$\mathbf{T}_{k+1} = \mathbf{R} \cdot \mathbf{T}_k$$
   $$\mathbf{N}_{k+1} = \mathbf{N}_k - \frac{\mathbf{v} \cdot \mathbf{N}_k}{\|\mathbf{v}\|^2} \mathbf{v}$$
   This guarantees uniform, non-twisting geometry across loops and vertical drops.
3. **Seam Welding & Auto-Colliders**:
   Extruded cross-sections generate both render meshes (triangulated with smooth vertex normals) and continuous 2D/3D polygon collision hulls for ReCaver's physics engine.

---

## 4. Rubyforge: Blender 4.x Live-Link Bridge

For complex organic models (bosses, statues, intricate architecture), modders work directly in Blender:

```
┌─────────────────────────┐                ┌─────────────────────────┐
│     Blender 4.x         │                │     RubyNeo Studio      │
│                         │                │                         │
│  * Modder edits mesh    │  WebSocket /   │  * Instant mesh refresh │
│  * Python add-on        │  Local IPC     │  * Collision boundary   │
│    ("Rubyforge")        │───────────────►│    auto-generated       │
│  * Auto-export glTF/GLB │                │  * Material mapping     │
└─────────────────────────┘                └─────────────────────────┘
```

1. **One-Click Push**: Pressing `Ctrl+Shift+E` inside Blender streams the active selection directly into RubyNeo via a local WebSocket connection (`localhost:18942`).
2. **Automated Collision Generation**: Convex hulls and bounding boxes are automatically computed from Blender collection tags (`#COL_MAIN`, `#COL_TRIGGER`).
3. **Zero Texture Loss**: Embedded PBR textures are unpacked, converted to compressed GPU formats (`.ktx2`, `.etc1`), and placed in the project's asset directory.
