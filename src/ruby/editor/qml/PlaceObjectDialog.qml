import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic as Controls

Rectangle {
    id: root
    required property var theme
    objectName: "PlaceObjectPicker"

    property var catalog: []
    property bool loading: true
    property string chosenKind: ""
    property string chosenKey: ""
    property string chosenName: ""
    property string chosenLibrary: ""
    property string iconFamily: ""
    property string libraryKey: "groundmeshes"
    property string libraryName: qsTr("Ground Meshes")
    property string biome: ""
    signal confirmed()
    signal cancelled()

    readonly property var biomes: ["", "Plains", "Forest", "Forgotten Keep", "Caves",
                                   "Fiery Depths", "Snowy", "Icecastle", "Wasteland",
                                   "Florennum", "House"]
    readonly property var primitives: [
        { kind: "primitive", key: "Water", name: qsTr("Water / Fluid Pool"),
          detail: qsTr("A textured water volume with a surface") },
        { kind: "primitive", key: "SpawnPoint", name: qsTr("Spawn Point"),
          detail: qsTr("Player entrance or checkpoint") },
        { kind: "primitive", key: "Portal", name: qsTr("Portal Gate"),
          detail: qsTr("A zone for transitioning between scenes") },
        { kind: "primitive", key: "Empty", name: qsTr("Empty Object"),
          detail: qsTr("A scene object ready for components") },
        { kind: "primitive", key: "CollisionShape", name: qsTr("Collision Shape"),
          detail: qsTr("A rectangle for 2.5D collision") },
        { kind: "primitive", key: "Terrain", name: qsTr("Terrain Outline"),
          detail: qsTr("An editable ground polygon and generated mesh") }
    ]

    readonly property color surface: theme.surface
    readonly property color raisedSurface: theme.raised
    readonly property color pressedSurface: theme.hover
    readonly property color outline: theme.border
    readonly property color textPrimary: theme.text
    readonly property color textSecondary: theme.muted
    readonly property color accent: theme.accent
    readonly property color accentFill: Qt.rgba(accent.r, accent.g, accent.b, 0.20)
    readonly property var tabIcons: ["\uf1b2", "\uf5fd", "\uf07b", "\uf067"]
    readonly property var counts: {
        const totals = [0, 0, 0]
        for (const entry of catalog) {
            if (entry.kind === "model")
                totals[0]++
            else if (entry.kind === "template" && entry.library === libraryKey)
                totals[1]++
            else if (entry.kind === "library")
                totals[2]++
        }
        return totals
    }

    readonly property var cards: {
        const query = search.text.trim().toLowerCase()
        const kinds = ["model", "template", "library", "primitive"]
        const kind = kinds[tabs.currentIndex]
        const filterBiome = biome.toLowerCase().replace(/ /g, "_")
        const entries = kind === "primitive" ? primitives : catalog
        return entries.filter(entry => entry.kind === kind &&
            (kind !== "template" || entry.library === libraryKey) &&
            (kind !== "template" || !filterBiome || entry.name.toLowerCase().includes(filterBiome)) &&
            (entry.name.toLowerCase().includes(query) || entry.detail.toLowerCase().includes(query)))
    }

    function activate(entry) {
        if (!entry)
            return
        if (entry.kind === "library") {
            libraryKey = entry.key
            libraryName = entry.name
            biome = ""
            search.clear()
            tabs.currentIndex = 1
            search.forceActiveFocus()
            return
        }
        chosenKind = entry.kind
        chosenKey = entry.key || ""
        chosenName = entry.name || ""
        chosenLibrary = entry.library || ""
        confirmed()
    }

    color: surface
    radius: 8
    border.color: outline
    palette.base: theme.canvas
    palette.text: textPrimary
    palette.highlight: theme.selection
    palette.highlightedText: theme.selectedText

    component PickerButton: Controls.Button {
        id: control
        property bool primary: false
        padding: 9
        horizontalPadding: 14
        opacity: control.enabled ? 1 : 0.5
        contentItem: Text {
            text: control.text
            font: control.font
            color: control.primary ? "#ffffff" : root.textPrimary
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 6
            color: control.primary ? (control.hovered ? root.theme.primaryHover : root.theme.primary)
                : (control.hovered || control.checked ? root.pressedSurface : root.raisedSurface)
            border.color: control.activeFocus ? root.theme.focus : root.outline
        }
    }

    component PickerTab: Controls.TabButton {
        id: control
        property string glyph: ""
        property int count: -1
        padding: 7
        horizontalPadding: 12
        width: implicitWidth
        implicitHeight: 34
        contentItem: Item {
            implicitWidth: label.implicitWidth
            implicitHeight: label.implicitHeight
            Row {
                id: label
                anchors.centerIn: parent
                spacing: 6
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: control.glyph
                    font.family: root.iconFamily
                    font.pixelSize: 12
                    color: control.checked ? root.accent : root.textSecondary
                }
                Text {
                    objectName: "PickerTabLabel"
                    anchors.verticalCenter: parent.verticalCenter
                    text: control.text
                    font.pixelSize: 13
                    font.weight: control.checked ? Font.DemiBold : Font.Medium
                    color: control.checked ? root.textPrimary : root.textSecondary
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: control.count >= 0
                    text: control.count
                    font.pixelSize: 11
                    color: control.checked ? root.accent : root.textSecondary
                }
            }
        }
        background: Rectangle {
            radius: height / 2
            color: control.checked ? root.accentFill :
                (control.hovered || control.down ? root.pressedSurface : root.raisedSurface)
            border.color: control.checked || control.visualFocus ? root.accent : root.outline
            Behavior on color { ColorAnimation { duration: 120 } }
        }
    }

    Shortcut { sequence: "Escape"; onActivated: root.cancelled() }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 9

        RowLayout {
            Layout.fillWidth: true
            spacing: 9

            Text {
                text: root.tabIcons[tabs.currentIndex] || ""
                font.family: root.iconFamily
                font.pixelSize: 19
                color: root.accent
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    text: [qsTr("Place 3D Model"), qsTr("Place Prefab — %1").arg(root.libraryName),
                           qsTr("Browse Archetype Libraries"), qsTr("Place Primitive / Logic")][tabs.currentIndex]
                    color: root.textPrimary
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                }
                Text {
                    color: root.textSecondary
                    font.pixelSize: 11
                    text: [qsTr("%1 models available").arg(root.cards.length),
                           qsTr("%1 templates in %2").arg(root.cards.length).arg(root.libraryName),
                           qsTr("%1 libraries discovered").arg(root.cards.length),
                           qsTr("Quick spawn markers")][tabs.currentIndex]
                }
            }

            Controls.ToolButton {
                id: closeButton
                objectName: "CloseObjectPicker"
                Accessible.name: qsTr("Close Add Object")
                implicitWidth: 32
                implicitHeight: 32
                padding: 0
                contentItem: Text {
                    text: "\uf00d"
                    font.family: root.iconFamily
                    font.pixelSize: 15
                    color: root.textSecondary
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    radius: 6
                    color: closeButton.down ? root.pressedSurface :
                        (closeButton.hovered ? root.raisedSurface : "transparent")
                    border.color: closeButton.visualFocus ? root.accent : "transparent"
                }
                onClicked: root.cancelled()
            }
        }

        Controls.TabBar {
            id: tabs
            objectName: "ObjectPickerTabs"
            Layout.fillWidth: true
            spacing: 6
            background: Item {}
            onCurrentIndexChanged: {
                search.clear()
                cardsView.currentIndex = 0
                cardsView.positionViewAtBeginning()
            }
            PickerTab { text: qsTr("3D Models"); glyph: root.tabIcons[0]; count: root.counts[0] }
            PickerTab { text: qsTr("Prefabs"); glyph: root.tabIcons[1]; count: root.counts[1] }
            PickerTab { text: qsTr("Libraries"); glyph: root.tabIcons[2]; count: root.counts[2] }
            PickerTab { text: qsTr("Primitives"); glyph: root.tabIcons[3] }
        }

        Controls.TextField {
            id: search
            Layout.fillWidth: true
            placeholderText: qsTr("Filter by name or type…")
            placeholderTextColor: root.textSecondary
            color: root.textPrimary
            padding: 9
            background: Rectangle {
                radius: 6
                color: root.raisedSurface
                border.color: search.activeFocus ? root.theme.focus : root.outline
            }
            onAccepted: root.activate(root.cards[cardsView.currentIndex])
            onTextChanged: cardsView.currentIndex = 0
            Keys.onDownPressed: {
                cardsView.forceActiveFocus()
                cardsView.currentIndex = Math.max(0, cardsView.currentIndex)
            }
            Component.onCompleted: forceActiveFocus()
        }

        Flow {
            Layout.fillWidth: true
            Layout.preferredHeight: visible ? implicitHeight : 0
            spacing: 5
            visible: tabs.currentIndex === 1 && root.libraryKey === "groundmeshes"

            Repeater {
                model: root.biomes
                PickerButton {
                    required property string modelData
                    text: modelData || qsTr("All")
                    padding: 5
                    horizontalPadding: 10
                    checkable: true
                    checked: modelData === root.biome
                    onClicked: {
                        root.biome = modelData
                        cardsView.currentIndex = 0
                        cardsView.positionViewAtBeginning()
                    }
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            GridView {
                id: cardsView
                anchors.fill: parent
                cellWidth: width / (width >= 540 ? 2 : 1)
                cellHeight: 61
                clip: true
                model: root.cards
                currentIndex: 0
                keyNavigationEnabled: true
                Keys.onReturnPressed: root.activate(root.cards[currentIndex])
                Keys.onEnterPressed: root.activate(root.cards[currentIndex])
                Controls.ScrollBar.vertical: Controls.ScrollBar {}

                delegate: Controls.ItemDelegate {
                    id: card
                    required property var modelData
                    required property int index
                    width: cardsView.cellWidth - 10
                    height: cardsView.cellHeight - 7
                    highlighted: cardsView.currentIndex === index
                    onClicked: root.activate(modelData)
                    background: Rectangle {
                        radius: 6
                        color: card.hovered || card.highlighted ? root.raisedSurface : root.surface
                        border.color: card.highlighted ? root.accent : root.outline
                    }
                    contentItem: RowLayout {
                        spacing: 12
                        Rectangle {
                            Layout.preferredWidth: 30
                            Layout.preferredHeight: 30
                            radius: 6
                            color: root.theme.hover
                            Text {
                                anchors.centerIn: parent
                                font.family: root.iconFamily
                                font.pixelSize: 14
                                color: card.modelData.kind === "model" ? root.theme.info : root.textSecondary
                                text: ({
                                    model: "\uf1b2", template: "\uf5fd",
                                    library: "\uf07b", primitive: "\uf067"
                                })[card.modelData.kind] || ""
                            }
                        }
                        Column {
                            Layout.fillWidth: true
                            Layout.alignment: Qt.AlignVCenter
                            spacing: 4
                            Text {
                                width: parent.width
                                text: card.modelData.name
                                color: root.palette.text
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                            }
                            Text {
                                width: parent.width
                                text: card.modelData.detail
                                color: root.textSecondary
                                font.pixelSize: 11
                                elide: Text.ElideMiddle
                            }
                        }
                    }
                }
            }

            Text {
                anchors.centerIn: parent
                visible: root.cards.length === 0
                color: root.textSecondary
                text: root.loading ? qsTr("Loading scene assets…") :
                      search.text.length ? qsTr("No matching assets.") : qsTr("No items in this category.")
            }
        }

        RowLayout {
            Layout.fillWidth: true
            PickerButton {
                text: qsTr("Browse Model…")
                visible: tabs.currentIndex === 0
                onClicked: root.activate({kind: "browse"})
            }
            Item { Layout.fillWidth: true }
            PickerButton { text: qsTr("Cancel"); onClicked: root.cancelled() }
            PickerButton {
                primary: true
                text: tabs.currentIndex === 2 ? qsTr("Open Library") : qsTr("Place Object")
                enabled: cardsView.currentIndex >= 0 && cardsView.currentIndex < root.cards.length
                onClicked: root.activate(root.cards[cardsView.currentIndex])
            }
        }
    }
}
