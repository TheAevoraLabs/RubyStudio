> Historical design notes. Use the [current architecture](../architecture.md) and [build instructions](../../README.md) for RubyGX today.

# 04 — QML Studio Panels & Index-FM Asset Browser

**Package Identifier**: `in.aevora.neo`  
**Internal Project**: RubyNeo  
**Public Identity**: Ruby / Ruby GX  
**Credit**: Quantum Creeper / Aevora Labs  

---

## 1. Overview & UI Philosophy

In legacy Ruby GG, UI elements were built with static `QtWidgets` (`QTreeWidget`, `QFormLayout`, `QTabWidget`). They suffered from rigid styling, poor animation support, high DPI scaling artifacts, and zero touch responsiveness.

In contrast, **Ruby Touch (Android)** proved that **Qt Quick / QML** provides:
- Fluid 60Hz/120Hz smooth scrolling and micro-animations.
- Modern CSS/declarative layout ergonomics.
- Elegant dark themes and high-contrast accessibility tokens.
- Instant responsive scaling across screen resolutions.

**RubyNeo standardizes all studio panels on QML**, embedding them directly into the Qt Widgets docking chassis using `QQuickWidget`.

---

## 2. The Hybrid Docking Architecture

```
┌────────────────────────────────────────────────────────────────────────┐
│ MainWindow (QMainWindow with KDDockWidgets or native QDockWidgets)     │
│                                                                        │
│ ┌─────────────────────────┐ ┌───────────────────┐ ┌──────────────────┐ │
│ │ QDockWidget             │ │ QWidget Container │ │ QDockWidget      │ │
│ │ ┌─────────────────────┐ │ │ ┌───────────────┐ │ │ ┌──────────────┐ │ │
│ │ │ QQuickWidget        │ │ │ │ ReCaver View  │ │ │ │ QQuickWidget │ │ │
│ │ │ - Scene Tree        │ │ │ │ (OpenGL 3.3)  │ │ │ │ - Inspector  │ │ │
│ │ │ - Entity Properties │ │ │ │               │ │ │ │ - Transform  │ │ │
│ │ └─────────────────────┘ │ │ └───────────────┘ │ │ └──────────────┘ │ │
│ └─────────────────────────┘ └───────────────────┘ └──────────────────┘ │
│ ┌────────────────────────────────────────────────────────────────────┐ │
│ │ Bottom QDockWidget: QQuickWidget                                   │ │
│ │ - Index-FM Asset Browser (Grid / List view, drag-and-drop assets)  │ │
│ │ - Graphy Neo Visual Node Timeline                                  │ │
│ └────────────────────────────────────────────────────────────────────┘ │
└────────────────────────────────────────────────────────────────────────┘
```

By wrapping QML inside `QQuickWidget`, RubyNeo gains:
1. **Multi-Window Tear-Off**: Panels can be detached, moved to secondary monitors, and docked anywhere using the desktop-native docking system.
2. **GPU Compositing**: Each QML panel renders via Qt Quick's hardware scenegraph, keeping animations butter-smooth.
3. **Shared Context**: A unified C++ backend exposes models (`ProjectModel`, `SceneTreeModel`, `AssetRegistry`) to QML via standard Qt properties and signals.

---

## 3. Index-FM: The Fluid Asset Browser

Ported and refined from `Ruby Touch`, **Index-FM** is the asset management heart of RubyNeo. It manages textures, 3D meshes (`.glb`, `.pod`), audio clips, and level maps.

### Key Capabilities:
- **Instant Thumbnail Caching**: High-speed asynchronous image generation for `.png`, `.pvr`, and `.etc1` textures.
- **Drag-and-Drop Scene Insertion**: Dragging a mesh or prefab from Index-FM directly into the ReCaver 3D viewport initiates an entity placement raycast.
- **Tagging & Filtering**: Instant search across project assets with category chips (`Textures`, `Meshes`, `Scripts`, `Maps`).
- **PBR Material Previewer**: Built-in 2D sphere thumbnail preview for custom shaders and materials.

```qml
// Example QML layout: IndexFmBrowser.qml
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import in.aevora.neo 1.0

Item {
    id: root
    GridView {
        id: assetGrid
        anchors.fill: parent
        cellWidth: 110; cellHeight: 130
        model: AssetRegistryModel

        delegate: Item {
            width: 100; height: 120
            Image {
                anchors.top: parent.top
                anchors.horizontalCenter: parent.horizontalCenter
                width: 80; height: 80
                source: model.thumbnailUrl
                fillMode: Image.PreserveAspectFit
            }
            Text {
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                text: model.fileName
                color: Theme.textPrimary
                font.pixelSize: 11
                elide: Text.ElideMiddle
            }
            Drag.active: mouseArea.drag.active
            Drag.supportedActions: Qt.CopyAction
            Drag.mimeData: { "application/x-caver-asset": model.assetPath }

            MouseArea {
                id: mouseArea
                anchors.fill: parent
                drag.target: parent
                onDoubleClicked: StudioBridge.openAsset(model.assetPath)
            }
        }
    }
}
```

---

## 4. Graphy Neo: Visual Scripting & Cutscene Director

Legacy Swordigo maps rely on coordinate triggers (`AreaTrigger`) connected to cryptic integer event IDs. **Graphy Neo** replaces raw integer ID management with a modern visual node graph:

```
┌─────────────────┐       ┌──────────────────────┐       ┌─────────────────┐
│  Area Trigger   │       │   Camera Pan Action  │       │  Dialog Action  │
│  "Room Entrance"│──────►│  Target: (120, 45)   │──────►│  Speaker: Hiro  │
│                 │ [out] │  Duration: 2.5s      │ [out] │  "Look ahead!"  │
└─────────────────┘       └──────────────────────┘       └─────────────────┘
```

1. **Interactive Node Canvas**: Built on high-performance QML canvas / shape items with bezier curves and pinch-to-zoom navigation.
2. **Bi-directional VLD Sync**: Graphy graphs serialize directly into the level's Protobuf event structures. Changes in the node graph update the live ReCaver triggers in memory.
3. **Execution Scrubbing**: During Play-In-Editor (PIE), active nodes pulse with glowing borders to visualize real-time event triggers and branch execution.

---

## 5. Theme Engine & Design Tokens

RubyNeo provides a unified theme manager accessible in both C++ and QML:
- **Aero Slate** (Default): Polished slate-gray dark mode matching the original Swordigo aesthetic.
- **Onyx Neon**: Deep black high-contrast OLED mode with electric blue and amber accents.
- **Classic Touch**: Touch-friendly large hit-target mode optimized for touchscreen laptops and tablets.
