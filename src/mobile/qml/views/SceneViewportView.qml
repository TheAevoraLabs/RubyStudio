import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ".."
import "../components"
import Ruby 1.0

Item {
    id: root

    property string scenePath: ""
    property string sceneName: ""
    property bool isModel: false
    property bool outlinerOpen: false
    property bool inspectorOpen: false
    /// Set by the inspector's maximise button; widens the dock to show the
    /// number pad without ever covering the whole viewport.
    property bool inspectorMaximized: false
    /// Collapses the console to a thin strip so the whole screen becomes 3D.
    property bool consoleCollapsed: true
    /// Master controls visibility toggle (hide/show all floating HUD and buttons)
    property bool controlsVisible: true
    /// WaterMesh Fluid Studio open state
    property bool waterStudioOpen: false

    signal backRequested()
    signal openScriptRequested(string path)

    // ── Geometry ───────────────────────────────────────────────────────────
    // The legacy QWidget pad was setFixedSize(160, 160) in raw PIXELS, which on
    // a 2.6x phone density is only ~61dp — far below the 48dp minimum touch
    // target once its dead zone is subtracted. The studio sizes it in design
    // units instead and lets NavPad's internal `unit` scale its geometry, so
    // the touch math stays identical while the pad becomes thumb-sized.
    readonly property real padSize: Theme.dp(54)
    readonly property real consoleHeight: Theme.dp(98)

    property bool forceBypassOrientation: false

    /// Landscape (or at least wide enough) to host the four-surface deck.
    readonly property bool studioFits: orientationTimedOut || forceBypassOrientation
                                       || root.width > root.height
                                       || (typeof screenOrientation !== "undefined" && screenOrientation && screenOrientation.isLandscape)

    readonly property var gizmoModes: [
        { name: qsTr("View"),   mode: 0, icon: "eye"    },
        { name: qsTr("Move"),   mode: 1, icon: "move"   },
        { name: qsTr("Rotate"), mode: 2, icon: "rotate" },
        { name: qsTr("Scale"),  mode: 3, icon: "scale"  }
    ]

    property var savedCameraState: null
    property bool viewportLoading: true
    property string loadFailure: ""
    property string loadingMessage: qsTr("Opening scene…")
    property bool exitAfterSave: false
    property string lastLoadedPath: ""
    readonly property bool inAnyMeshEdit: (typeof viewportItem !== "undefined" && viewportItem)
                                          ? (viewportItem.meshEditActive || viewportItem.waterEditActive)
                                          : false

    function startLoading(status) {
        root.viewportLoading = true
        if (status) root.loadingMessage = status
    }

    function requestExit() {
        if (viewportItem.waterEditActive) {
            viewportItem.discardWaterMeshEdit()
            return true
        }
        if (viewportItem.meshEditActive) {
            viewportItem.discardMeshEdit()
            return true
        }
        if (viewportItem.dirty) {
            unsavedExitDialog.open()
            return true
        }
        doExit()
        return true
    }

    function doExit() {
        if (typeof screenOrientation !== "undefined" && screenOrientation)
            screenOrientation.lockPortrait()
        if (typeof androidContext !== "undefined" && androidContext)
            androidContext.lockPortrait()
        root.backRequested()
    }

    function handleBack() {
        return requestExit()
    }

    function proceedToCodeEditor() {
        if (typeof screenOrientation !== "undefined" && screenOrientation)
            screenOrientation.lockPortrait()
        if (typeof androidContext !== "undefined" && androidContext)
            androidContext.lockPortrait()
        root.openScriptRequested(root.scenePath)
    }

    property bool viewportConstructed: false
    property bool orientationTimedOut: false
    readonly property bool viewportSurfaceReady: Qt.platform.os !== "android" || width > height || orientationTimedOut
    Timer {
        interval: 850
        running: !root.viewportSurfaceReady
        onTriggered: root.orientationTimedOut = true
    }
    onViewportSurfaceReadyChanged: {
        if (viewportSurfaceReady)
            loadCurrentPath()
    }

    function loadCurrentPath() {
        if (!viewportConstructed || !viewportSurfaceReady)
            return
        if (scenePath.length > 0 && scenePath !== lastLoadedPath) {
            lastLoadedPath = scenePath
            root.loadFailure = ""
            root.startLoading(qsTr("Reading document…"))
            var parts = scenePath.split("/")
            root.sceneName = parts[parts.length - 1]
            var low = scenePath.toLowerCase()
            if (root.isModel || low.endsWith(".pod") || low.endsWith(".glb") || low.endsWith(".obj") || low.endsWith(".fbx")) {
                root.isModel = true
                viewportItem.loadModel(scenePath)
            } else {
                root.isModel = false
                viewportItem.loadSceneAsync(scenePath)
            }
            if (root.savedCameraState) {
                viewportItem.setCameraState(root.savedCameraState)
            }
        }
    }

    // ── Orientation policy ─────────────────────────────────────────────────
    Component.onCompleted: {
        root.viewportConstructed = true
        root.viewportLoading = true
        if (typeof screenOrientation !== "undefined" && screenOrientation)
            screenOrientation.lockLandscape()
        else if (typeof androidContext !== "undefined" && androidContext)
            androidContext.lockLandscape()
        loadCurrentPath()
    }

    // Hand the app's normal portrait policy back when the editor is popped, so
    // the rest of the (portrait) app is unaffected.
    Component.onDestruction: {
        if (typeof screenOrientation !== "undefined" && screenOrientation)
            screenOrientation.lockPortrait()
        if (typeof androidContext !== "undefined" && androidContext)
            androidContext.lockPortrait()
    }

    StackView.onActivated: {
        if (typeof screenOrientation !== "undefined" && screenOrientation)
            screenOrientation.lockLandscape()
        else if (typeof androidContext !== "undefined" && androidContext)
            androidContext.lockLandscape()
        loadCurrentPath()
    }

    onScenePathChanged: loadCurrentPath()

    // ── Transient toast for save results ──────────────────────────────────
    property string toastText: ""
    property bool toastIsError: false

    function showToast(message, isError) {
        root.toastText = message
        root.toastIsError = isError === true
        toastTimer.restart()
    }

    Timer {
        id: toastTimer
        interval: 2600
        onTriggered: root.toastText = ""
    }

    // ── 3D viewport — the base layer ───────────────────────────────────────
    RubyQuickViewport {
        id: viewportItem
        anchors.fill: parent
        visible: root.viewportSurfaceReady
        holdToSelect: (typeof rubySettings !== "undefined" && rubySettings) ? rubySettings.holdToSelect : false

        onSceneLoaded: root.viewportLoading = false
        onModelLoaded: root.viewportLoading = false
        onIsSceneLoadingChanged: {
            if (!isSceneLoading) {
                root.viewportLoading = false
                root.loadFailure = lastError
            }
        }
        onObjectPlaced: (name) => root.showToast(qsTr("Placed %1").arg(name), false)

        // ── Touch selection (desktop single-click parity) ───────────────────
        // Selection and framing are resolved in C++ straight from the raw touch
        // stream (RubyQuickViewport::touchEvent): a tap picks the object under
        // the finger exactly like a desktop left click, a tap on empty space
        // deselects, and a second tap within the double-tap window frames the
        // object. There is deliberately no QML TapHandler here any more — it
        // used to swallow the tap and force selection onto a 0.45 s long-press,
        // which is most of why selecting anything felt unreliable.
        onObjectTapped: (index, doubleTap) => {
            if (index >= 0) {
                var objData = viewportItem.getSelectedObjectData()
                var name = objData.name || objData.template || qsTr("Object #%1").arg(index)
                if (typeof screenOrientation !== "undefined" && screenOrientation)
                    screenOrientation.vibrateTouch(doubleTap ? 30 : 20)
                root.showToast(doubleTap
                               ? qsTr("Framed %1").arg(name)
                               : qsTr("Selected: %1").arg(name), false)
            } else if (!doubleTap) {
                if (typeof screenOrientation !== "undefined" && screenOrientation)
                    screenOrientation.vibrateTouch(12)
                root.showToast(qsTr("Deselected"), false)
            }
        }

        onMeshEditActiveChanged: {
            if (viewportItem.meshEditActive) {
                root.outlinerOpen = false
                root.inspectorOpen = false
                root.waterStudioOpen = false
                // A new edit starts with the style bar closed and pulls the
                // tuning back from the viewport, so the steppers never show a
                // value carried over from the previous object.
                root.styleBarOpen = false
                root.refreshZypherTuning()
            }
        }

        onWaterEditActiveChanged: {
            if (viewportItem.waterEditActive) {
                root.outlinerOpen = false
                root.inspectorOpen = false
                root.waterStudioOpen = false
                root.styleBarOpen = false
            }
        }

        onSceneSaved: (path) => {
            if (root.exitAfterSave) {
                root.exitAfterSave = false
                unsavedExitDialog.close()
                root.doExit()
            } else {
                root.showToast(qsTr("Saved %1").arg(root.sceneName), false)
            }
        }
        onSimulationStateChanged: updateExclusionTimer.restart()
        onLastErrorChanged: {
            root.exitAfterSave = false
            if (viewportItem.lastError.length > 0)
                root.showToast(viewportItem.lastError, true)
        }

        function updateExclusionRects() {
            viewportItem.clearTouchExclusionRects()
            var padMargin = Theme.dp(16) // Generous finger boundary around controls

            // Bottom control deck (MovePad, Center mode pill, FlyPad)
            if (controlDeck.visible) {
                var pMove = controlDeck.mapToItem(viewportItem, movePad.x, movePad.y)
                viewportItem.addTouchExclusionRect(pMove.x - padMargin, pMove.y - padMargin,
                                                  movePad.width + padMargin * 2, movePad.height + padMargin * 2)

                var pFly = controlDeck.mapToItem(viewportItem, flyPad.x, flyPad.y)
                viewportItem.addTouchExclusionRect(pFly.x - padMargin, pFly.y - padMargin,
                                                  flyPad.width + padMargin * 2, flyPad.height + padMargin * 2)

                if (typeof centerGizmoBar !== "undefined" && centerGizmoBar.visible) {
                    var pGizmoBar = controlDeck.mapToItem(viewportItem, centerGizmoBar.x, centerGizmoBar.y)
                    viewportItem.addTouchExclusionRect(pGizmoBar.x - padMargin, pGizmoBar.y - padMargin,
                                                      centerGizmoBar.width + padMargin * 2, centerGizmoBar.height + padMargin * 2)
                }
            }

            // Right-edge precision controls (D-Pad, Rotate buttons, Z-depth nudge buttons)
            if (rightEdgeControls.visible) {
                var pRight = rightEdgeControls.mapToItem(viewportItem, 0, 0)
                viewportItem.addTouchExclusionRect(pRight.x - padMargin, pRight.y - padMargin,
                                                  rightEdgeControls.width + padMargin * 2, rightEdgeControls.height + padMargin * 2)
            }

            // Left-edge controls (Place, Delete, Back)
            if (leftEdgeControls.visible) {
                var pLeft = leftEdgeControls.mapToItem(viewportItem, 0, 0)
                viewportItem.addTouchExclusionRect(pLeft.x - padMargin, pLeft.y - padMargin,
                                                  leftEdgeControls.width + padMargin * 2, leftEdgeControls.height + padMargin * 2)
            }

            // Top HUD identity & menu pills
            if (leftHud.visible) {
                var pLeftHud = leftHud.mapToItem(viewportItem, 0, 0)
                viewportItem.addTouchExclusionRect(pLeftHud.x - padMargin, pLeftHud.y - padMargin,
                                                  leftHud.width + padMargin * 2, leftHud.height + padMargin * 2)
            }
            if (meshEditToolbar.visible) {
                var pMeshBar = meshEditToolbar.mapToItem(viewportItem, 0, 0)
                viewportItem.addTouchExclusionRect(pMeshBar.x - padMargin, pMeshBar.y - padMargin,
                                                  meshEditToolbar.width + padMargin * 2, meshEditToolbar.height + padMargin * 2)
            }
            if (waterEditToolbar.visible) {
                var pWaterBar = waterEditToolbar.mapToItem(viewportItem, 0, 0)
                viewportItem.addTouchExclusionRect(pWaterBar.x - padMargin, pWaterBar.y - padMargin,
                                                  waterEditToolbar.width + padMargin * 2, waterEditToolbar.height + padMargin * 2)
            }
            if (animBar.visible) {
                var pAnimBar = animBar.mapToItem(viewportItem, 0, 0)
                viewportItem.addTouchExclusionRect(pAnimBar.x - padMargin, pAnimBar.y - padMargin,
                                                  animBar.width + padMargin * 2, animBar.height + padMargin * 2)
            }
            if (waterStudioPanel.open && waterStudioPanel.visible) {
                var pWaterPanel = waterStudioPanel.mapToItem(viewportItem, 0, 0)
                viewportItem.addTouchExclusionRect(pWaterPanel.x, pWaterPanel.y,
                                                  waterStudioPanel.width, waterStudioPanel.height)
            }

            // An open sheet owns the screen: its scrim swallows taps, and the
            // camera must not orbit or select objects behind it either.
            if (viewportMenu.isOpen || (waterStudioPanel.open && waterStudioPanel.visible)) {
                viewportItem.addTouchExclusionRect(0, 0, viewportItem.width, viewportItem.height)
            }
        }

        onWidthChanged: updateExclusionTimer.restart()
        onHeightChanged: updateExclusionTimer.restart()
    }

    Timer {
        id: updateExclusionTimer
        interval: 100
        repeat: false
        onTriggered: viewportItem.updateExclusionRects()
    }

    Repeater {
        model: viewportItem.meshEditActive ? viewportItem.meshHandles : []
        delegate: Item {
            required property var modelData
            z: 15
            width: Theme.dp(44)
            height: width
            x: modelData.x * root.width - width / 2
            y: modelData.y * root.height - height / 2
            Rectangle {
                width: Theme.dp(11)
                height: width
                anchors.centerIn: parent
                transform: Translate { x: vertexDrag.travel.x; y: vertexDrag.travel.y }
                radius: width / 2
                color: modelData.index === viewportItem.selectedMeshVertex ? Theme.colorWarning : Theme.accentInk
                border.color: Theme.surface0
                border.width: 2
            }
            TapHandler { onTapped: viewportItem.selectMeshVertex(modelData.index) }
            DragHandler {
                id: vertexDrag
                target: null
                enabled: modelData.xx !== undefined
                property point travel: Qt.point(0, 0)
                onActiveTranslationChanged: if (active) travel = activeTranslation
                onActiveChanged: {
                    if (active) {
                        travel = Qt.point(0, 0)
                        viewportItem.selectMeshVertex(modelData.index)
                    } else {
                        const dx = travel.x / root.width
                        const dy = travel.y / root.height
                        const area = modelData.xx * modelData.yy - modelData.xy * modelData.yx
                        if (Math.abs(area) > 1e-10 && (dx || dy))
                            viewportItem.dragSelected((dx * modelData.yy - dy * modelData.yx) / area,
                                (dy * modelData.xx - dx * modelData.xy) / area, 0)
                        travel = Qt.point(0, 0)
                    }
                }
            }
        }
    }

    Rectangle {
        id: meshEditToolbar
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Theme.dp(12)
        width: Math.min(parent.width - Theme.dp(24), Theme.dp(680))
        height: terrainControls.implicitHeight + Theme.dp(16)
        radius: Theme.dp(14)
        color: Theme.surface1
        border.color: Theme.borderSubtle
        z: 30
        visible: viewportItem.meshEditActive

        ColumnLayout {
            id: terrainControls
            anchors.fill: parent
            anchors.margins: Theme.dp(8)
            spacing: Theme.dp(3)
            RowLayout {
                Layout.fillWidth: true
                ComboBox {
                    id: terrainGenerator
                    textRole: "label"
                    valueRole: "key"
                    model: [
                        { key: "boulder", label: "Boulder" },
                        { key: "boulderx", label: "Caver" },
                        { key: "zypher", label: "Zypher" }
                    ]
                    currentIndex: indexOfValue(root.genMode)
                    Accessible.name: qsTr("Terrain generator")
                    onActivated: root.setGenerator(currentValue)
                }
                Label {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    color: Theme.textSecondary
                    text: viewportItem.selectedMeshVertex < 0 ? qsTr("Tap a vertex")
                        : qsTr("Vertex %1 of %2").arg(viewportItem.selectedMeshVertex + 1).arg(viewportItem.meshVertexCount)
                }
                Button { text: qsTr("Cancel"); onClicked: viewportItem.discardMeshEdit() }
                Button { text: qsTr("Apply"); highlighted: true; onClicked: viewportItem.applyMeshEdit() }
            }
            RowLayout {
                Layout.fillWidth: true
                Button {
                    text: qsTr("Split edge")
                    enabled: viewportItem.selectedMeshVertex >= 0
                    onClicked: viewportItem.insertMeshVertex(viewportItem.selectedMeshVertex, 0, 0)
                }
                Button {
                    text: qsTr("Delete vertex")
                    enabled: viewportItem.selectedMeshVertex >= 0 && viewportItem.meshVertexCount > 3
                    onClicked: viewportItem.deleteMeshVertex(viewportItem.selectedMeshVertex)
                }
                Button {
                    text: qsTr("Depth −")
                    enabled: viewportItem.selectedMeshVertex >= 0
                    onClicked: viewportItem.adjustMeshEditZ(-1)
                }
                Button {
                    text: qsTr("Depth +")
                    enabled: viewportItem.selectedMeshVertex >= 0
                    onClicked: viewportItem.adjustMeshEditZ(1)
                }
                Item { Layout.fillWidth: true }
                Button {
                    visible: root.zypherMode
                    text: root.styleBarOpen ? qsTr("Hide profile") : qsTr("Zypher profile")
                    onClicked: {
                        root.styleBarOpen = !root.styleBarOpen
                        if (root.styleBarOpen) root.refreshZypherTuning()
                    }
                }
            }
        }
    }

    // ── Water Mesh (W-Mesh) Floating Control Bar ───────────────────────────
    GlassmorphicOverlay {
        id: waterEditToolbar
        anchors.top: leftHud.bottom
        anchors.right: root.width > root.height ? parent.right : undefined
        anchors.horizontalCenter: root.width > root.height ? undefined : parent.horizontalCenter
        anchors.topMargin: root.width > root.height ? Theme.dp(6) : Theme.dp(8)
        anchors.rightMargin: root.width > root.height ? Theme.dp(6) : 0
        height: Theme.dp(40)
        width: Math.min(parent.width - Theme.dp(16), waterToolbarRow.implicitWidth + Theme.dp(24))
        z: 30
        visible: viewportItem.waterEditActive
        clip: true

        Flickable {
            id: waterToolbarFlickable
            anchors.fill: parent
            contentWidth: waterToolbarRow.implicitWidth + Theme.dp(16)
            contentHeight: height
            flickableDirection: Flickable.HorizontalFlick
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            Row {
                id: waterToolbarRow
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: Theme.dp(8)
                spacing: Theme.dp(5)

                // Identity & Dimension Badge
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    height: Theme.dp(28)
                    width: wBadgeRow.implicitWidth + Theme.dp(12)
                    radius: Theme.radiusSm
                    color: Theme.alpha("#06b6d4", 0.22)
                    border.color: "#06b6d4"
                    border.width: 1

                    Row {
                        id: wBadgeRow
                        anchors.centerIn: parent
                        spacing: Theme.dp(4)
                        Icon { name: "water"; size: Theme.dp(12); color: "#06b6d4" }
                        Text {
                            text: qsTr("Water %1×%2").arg(Math.round(viewportItem.waterEditWidth)).arg(Math.round(viewportItem.waterEditHeight))
                            font.pixelSize: Theme.dp(11)
                            font.weight: Font.Bold
                            color: "#06b6d4"
                        }
                    }
                }

                // Discard Button
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    height: Theme.dp(28)
                    width: discardWRow.implicitWidth + Theme.dp(10)
                    radius: Theme.radiusSm
                    color: Theme.alpha(Theme.surface2, 0.9)
                    border.color: Theme.borderSubtle
                    border.width: 1
                    Row {
                        id: discardWRow
                        anchors.centerIn: parent
                        spacing: Theme.dp(3)
                        Icon { name: "close"; size: Theme.dp(13); color: Theme.colorErrorBright }
                        Text { text: qsTr("Discard"); font.pixelSize: Theme.dp(11); font.weight: Font.Medium; color: Theme.textPrimary }
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            if (typeof screenOrientation !== "undefined" && screenOrientation) screenOrientation.vibrateTouch(25)
                            viewportItem.discardWaterMeshEdit()
                        }
                    }
                }

                // Reset to Rect Button
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    height: Theme.dp(28)
                    width: resetRectRow.implicitWidth + Theme.dp(8)
                    radius: Theme.radiusSm
                    color: Theme.alpha(Theme.surface2, 0.9)
                    border.color: Theme.borderSubtle
                    border.width: 1
                    Row {
                        id: resetRectRow
                        anchors.centerIn: parent
                        spacing: Theme.dp(3)
                        Icon { name: "rotate"; size: Theme.dp(12); color: Theme.textSecondary }
                        Text { text: qsTr("Reset"); font.pixelSize: Theme.dp(11); color: Theme.textSecondary }
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            if (typeof screenOrientation !== "undefined" && screenOrientation) screenOrientation.vibrateTouch(20)
                            viewportItem.resetWaterEditToRect()
                        }
                    }
                }

                // Divider
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 1
                    height: Theme.dp(18)
                    color: Theme.borderSubtle
                }

                // Previous Corner Button
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: Theme.dp(24)
                    height: Theme.dp(28)
                    radius: Theme.radiusSm
                    color: Theme.alpha(Theme.surface2, 0.85)
                    border.color: Theme.borderSubtle
                    border.width: 1
                    Icon {
                        anchors.centerIn: parent
                        name: "chevron-left"
                        size: Theme.dp(12)
                        color: Theme.textPrimary
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            if (typeof screenOrientation !== "undefined" && screenOrientation) screenOrientation.vibrateTouch(15)
                            viewportItem.selectPrevWaterVertex()
                        }
                    }
                }

                // Corner Name Badge
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    height: Theme.dp(28)
                    width: wVertBadgeText.implicitWidth + Theme.dp(12)
                    radius: Theme.radiusSm
                    color: Theme.alpha("#06b6d4", 0.18)
                    border.color: Theme.alpha("#06b6d4", 0.50)
                    border.width: 1
                    Text {
                        id: wVertBadgeText
                        anchors.centerIn: parent
                        readonly property var cornerNames: ["TL", "TR", "BR", "BL"]
                        text: cornerNames[viewportItem.selectedWaterVertex % 4] || "TL"
                        font.pixelSize: Theme.dp(10)
                        font.weight: Font.Bold
                        color: "#06b6d4"
                    }
                }

                // Next Corner Button
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: Theme.dp(24)
                    height: Theme.dp(28)
                    radius: Theme.radiusSm
                    color: Theme.alpha(Theme.surface2, 0.85)
                    border.color: Theme.borderSubtle
                    border.width: 1
                    Icon {
                        anchors.centerIn: parent
                        name: "chevron-right"
                        size: Theme.dp(12)
                        color: Theme.textPrimary
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            if (typeof screenOrientation !== "undefined" && screenOrientation) screenOrientation.vibrateTouch(15)
                            viewportItem.selectNextWaterVertex()
                        }
                    }
                }

                // Divider
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 1
                    height: Theme.dp(18)
                    color: Theme.borderSubtle
                }

                // Width Steppers: [-] W [+]
                Row {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: Theme.dp(2)

                    Rectangle {
                        width: Theme.dp(22)
                        height: Theme.dp(28)
                        radius: Theme.radiusSm
                        color: Theme.alpha(Theme.surface2, 0.85)
                        border.color: Theme.borderSubtle
                        border.width: 1
                        Text { anchors.centerIn: parent; text: "-"; font.pixelSize: Theme.dp(13); font.weight: Font.Bold; color: Theme.textPrimary }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                if (typeof screenOrientation !== "undefined" && screenOrientation) screenOrientation.vibrateTouch(15)
                                viewportItem.adjustWaterWidth(-20.0)
                            }
                        }
                    }
                    Rectangle {
                        height: Theme.dp(28)
                        width: wText.implicitWidth + Theme.dp(8)
                        radius: Theme.radiusSm
                        color: Theme.alpha(Theme.surface3, 0.6)
                        border.color: Theme.borderSubtle
                        border.width: 1
                        Text { id: wText; anchors.centerIn: parent; text: qsTr("W"); font.pixelSize: Theme.dp(10); font.weight: Font.Bold; color: Theme.textSecondary }
                    }
                    Rectangle {
                        width: Theme.dp(22)
                        height: Theme.dp(28)
                        radius: Theme.radiusSm
                        color: Theme.alpha(Theme.surface2, 0.85)
                        border.color: Theme.borderSubtle
                        border.width: 1
                        Text { anchors.centerIn: parent; text: "+"; font.pixelSize: Theme.dp(13); font.weight: Font.Bold; color: Theme.textPrimary }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                if (typeof screenOrientation !== "undefined" && screenOrientation) screenOrientation.vibrateTouch(15)
                                viewportItem.adjustWaterWidth(20.0)
                            }
                        }
                    }
                }

                // Height Steppers: [-] H [+]
                Row {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: Theme.dp(2)

                    Rectangle {
                        width: Theme.dp(22)
                        height: Theme.dp(28)
                        radius: Theme.radiusSm
                        color: Theme.alpha(Theme.surface2, 0.85)
                        border.color: Theme.borderSubtle
                        border.width: 1
                        Text { anchors.centerIn: parent; text: "-"; font.pixelSize: Theme.dp(13); font.weight: Font.Bold; color: Theme.textPrimary }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                if (typeof screenOrientation !== "undefined" && screenOrientation) screenOrientation.vibrateTouch(15)
                                viewportItem.adjustWaterHeight(-20.0)
                            }
                        }
                    }
                    Rectangle {
                        height: Theme.dp(28)
                        width: hText.implicitWidth + Theme.dp(8)
                        radius: Theme.radiusSm
                        color: Theme.alpha(Theme.surface3, 0.6)
                        border.color: Theme.borderSubtle
                        border.width: 1
                        Text { id: hText; anchors.centerIn: parent; text: qsTr("H"); font.pixelSize: Theme.dp(10); font.weight: Font.Bold; color: Theme.textSecondary }
                    }
                    Rectangle {
                        width: Theme.dp(22)
                        height: Theme.dp(28)
                        radius: Theme.radiusSm
                        color: Theme.alpha(Theme.surface2, 0.85)
                        border.color: Theme.borderSubtle
                        border.width: 1
                        Text { anchors.centerIn: parent; text: "+"; font.pixelSize: Theme.dp(13); font.weight: Font.Bold; color: Theme.textPrimary }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                if (typeof screenOrientation !== "undefined" && screenOrientation) screenOrientation.vibrateTouch(15)
                                viewportItem.adjustWaterHeight(20.0)
                            }
                        }
                    }
                }

                // Divider
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 1
                    height: Theme.dp(18)
                    color: Theme.borderSubtle
                }

                // Apply Button
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    height: Theme.dp(28)
                    width: applyWRow.implicitWidth + Theme.dp(14)
                    radius: Theme.radiusSm
                    color: Theme.colorSuccess
                    Row {
                        id: applyWRow
                        anchors.centerIn: parent
                        spacing: Theme.dp(3)
                        Icon { name: "check"; size: Theme.dp(13); color: "#ffffff" }
                        Text { text: qsTr("Apply"); font.pixelSize: Theme.dp(11); font.weight: Font.Bold; color: "#ffffff" }
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            if (typeof screenOrientation !== "undefined" && screenOrientation) screenOrientation.vibrateTouch(25)
                            viewportItem.applyWaterMeshEdit()
                        }
                    }
                }
            }
        }
    }

    // ── Mesh style bar (Zypher look) ───────────────────────────────────────
    //
    // The old ZypherLookPanel was a 272x430dp side window with text fields for
    // the tuning numbers. It is now a thin bottom bar the same height as the
    // viewport console, opened by the pencil button in the mesh-edit toolbar and
    // smoothly revealed upward. Numeric tuning lives in the floating
    // BubbleStepper pads on the right — press-and-hold +/- instead of a keyboard.
    property bool styleBarOpen: false
    property real zypFreq: 6
    property real zypDepth: 14
    property real zypMinColl: 8

    // ── Ground-mesh generator mode (Boulder / Zenith / Zypher) ─────────────
    // The desktop edition's Generator combo, ported as a touch segmented
    // control for the in-scene editor. rubySettings is the single source of
    // truth: its setter persists AND pushes into boulderx synchronously, so
    // every generator-gated affordance below re-evaluates the moment a segment
    // is tapped (zypherActive() alone has no notify signal and would freeze).
    readonly property string genMode: (typeof rubySettings !== "undefined" && rubySettings)
                                      ? rubySettings.groundGenerator
                                      : (viewportItem.zypherActive() ? "zypher" : "boulder")
    readonly property bool zypherMode: root.genMode === "zypher"

    function setGenerator(id) {
        if (id === root.genMode) return
        if (typeof screenOrientation !== "undefined" && screenOrientation)
            screenOrientation.vibrateTouch(15)
        if (typeof rubySettings !== "undefined" && rubySettings)
            rubySettings.groundGenerator = id
        if (id !== "zypher" && root.styleBarOpen)
            root.styleBarOpen = false
        if (id === "zypher")
            root.refreshZypherTuning()
        // Re-run the open edit's generation path with the new engine so the
        // switch shows new geometry immediately, not at the next commit.
        viewportItem.refreshMeshEditPreview()
    }

    function refreshZypherTuning() {
        if (typeof rubySettings === "undefined" || !rubySettings) return
        var s = rubySettings.getZypherLook()
        if (!s) return
        root.zypFreq = s.frequency
        root.zypDepth = s.depth
        root.zypMinColl = s.minCollisionRadius
    }

    // Reveal container: animating its height (clipped) is what makes the bar
    // grow smoothly out of the bottom edge instead of popping in.
    Item {
        id: styleDock
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: meshEditToolbar.top
        height: (root.styleBarOpen && viewportItem.meshEditActive
                 && root.zypherMode) ? root.consoleHeight : 0
        clip: true
        z: 28
        visible: height > 0.5 || root.styleBarOpen

        Behavior on height { NumberAnimation { duration: Theme.durMed; easing.type: Easing.OutCubic } }

        MeshStyleBar {
            id: meshStyleBar
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: Theme.dp(6)
            anchors.rightMargin: Theme.dp(6)
            anchors.bottomMargin: Theme.dp(4)
            height: root.consoleHeight - Theme.dp(8)
            host: viewportItem
            modeActive: root.zypherMode
            onCloseRequested: root.styleBarOpen = false
            onZypherStylesChanged: root.refreshZypherTuning()
        }
    }

    // ── Floating numeric bubbles (Zypher tuning, right side) ──────────────
    // Frequency = features per 100 unit, Depth/radius = feature size, Min radius
    // = the size below which a feature casts no collision. Hold + / - to ramp.
    Column {
        id: zypBubbles
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.rightMargin: Theme.dp(6)
        spacing: Theme.dp(8)
        z: 29
        visible: root.styleBarOpen && viewportItem.meshEditActive
                 && root.zypherMode
        opacity: visible ? 1.0 : 0.0

        Behavior on opacity { NumberAnimation { duration: Theme.durFast } }

        BubbleStepper {
            anchors.horizontalCenter: parent.horizontalCenter
            label: qsTr("FREQ")
            step: 0.5; decimals: 1
            value: root.zypFreq
            onStepped: (delta) => {
                var nv = Math.max(0.5, Math.min(30.0, root.zypFreq + delta))
                if (Math.abs(nv - root.zypFreq) < 1e-6) return
                root.zypFreq = nv
                rubySettings.setZypherLook("", "", nv, -1, -1)
                viewportItem.refreshMeshEditPreview()
            }
        }

        BubbleStepper {
            anchors.horizontalCenter: parent.horizontalCenter
            label: qsTr("DEPTH")
            tone: Theme.colorModel
            step: 1.0; decimals: 0
            value: root.zypDepth
            onStepped: (delta) => {
                var nv = Math.max(0.0, Math.min(120.0, root.zypDepth + delta))
                if (Math.abs(nv - root.zypDepth) < 1e-6) return
                root.zypDepth = nv
                rubySettings.setZypherLook("", "", -1, nv, -1)
                viewportItem.refreshMeshEditPreview()
            }
        }

        BubbleStepper {
            anchors.horizontalCenter: parent.horizontalCenter
            label: qsTr("MIN R")
            tone: Theme.colorWarning
            step: 1.0; decimals: 0
            value: root.zypMinColl
            onStepped: (delta) => {
                var nv = Math.max(0.0, Math.min(120.0, root.zypMinColl + delta))
                if (Math.abs(nv - root.zypMinColl) < 1e-6) return
                root.zypMinColl = nv
                rubySettings.setZypherLook("", "", -1, -1, nv)
                viewportItem.refreshMeshEditPreview()
            }
        }
    }

    Rectangle {
        id: leftHud
        anchors { left: parent.left; right: parent.right; top: parent.top }
        height: Theme.dp(46)
        color: Theme.surface1
        z: 24

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.dp(4)
            anchors.rightMargin: Theme.dp(4)
            spacing: Theme.dp(4)

            IconButton {
                iconName: "arrow-left"
                buttonSize: Theme.dp(42)
                onClicked: root.requestExit()
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                Label {
                    Layout.fillWidth: true
                    text: root.sceneName + (viewportItem.dirty ? " •" : "")
                    elide: Text.ElideMiddle
                    color: Theme.textPrimary
                    font.bold: true
                }
                Label {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    text: viewportItem.meshEditActive
                        ? (viewportItem.groundGeneratorStatus || qsTr("%1 vertices").arg(viewportItem.meshVertexCount))
                        : root.isModel ? qsTr("%1 meshes · %2 triangles").arg(viewportItem.meshCount).arg(viewportItem.triangleCount)
                        : qsTr("%1 objects").arg(viewportItem.objectCount)
                    color: Theme.textSecondary
                    font.pixelSize: Theme.dp(11)
                }
            }

            Row {
                id: rightHud
                visible: !root.isModel && !root.inAnyMeshEdit
                spacing: Theme.dp(3)
                IconButton { iconName: "undo"; enabled: viewportItem.canUndo; buttonSize: Theme.dp(38); onClicked: viewportItem.undo() }
                IconButton { iconName: "redo"; enabled: viewportItem.canRedo; buttonSize: Theme.dp(38); onClicked: viewportItem.redo() }
                Button {
                    visible: viewportItem.canMeshEdit
                    text: qsTr("Terrain")
                    onClicked: viewportItem.beginMeshEdit()
                }
                IconButton {
                    iconName: "layers"
                    buttonSize: Theme.dp(40)
                    tint: root.outlinerOpen ? Theme.accentInk : Theme.textSecondary
                    onClicked: {
                        root.outlinerOpen = !root.outlinerOpen
                        if (root.outlinerOpen) root.inspectorOpen = false
                        updateExclusionTimer.restart()
                    }
                }
                IconButton {
                    iconName: "sliders-vertical"
                    buttonSize: Theme.dp(40)
                    tint: root.inspectorOpen ? Theme.accentInk : Theme.textSecondary
                    onClicked: {
                        root.inspectorOpen = !root.inspectorOpen
                        if (root.inspectorOpen) root.outlinerOpen = false
                        updateExclusionTimer.restart()
                    }
                }
                IconButton { iconName: "save"; enabled: viewportItem.dirty; buttonSize: Theme.dp(40); onClicked: viewportItem.saveScene() }
            }
            IconButton {
                iconName: "more-vertical"
                buttonSize: Theme.dp(40)
                onClicked: viewportMenu.open(false)
            }
        }
    }

    // ── Compact Coordinate & Step Readout HUD (top-left below leftHud) ──────
    GlassmorphicOverlay {
        id: coordsHud
        anchors.top: leftHud.bottom
        anchors.left: parent.left
        anchors.topMargin: Theme.dp(4)
        anchors.leftMargin: Theme.dp(6)
        height: Theme.dp(26)
        width: Math.min(coordsRow.implicitWidth + Theme.dp(12), root.width * 0.45)
        z: 12
        visible: root.controlsVisible && !root.outlinerOpen && !root.inAnyMeshEdit
        opacity: visible ? 1.0 : 0.0

        Behavior on opacity { NumberAnimation { duration: Theme.durFast } }

        Row {
            id: coordsRow
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: Theme.dp(6)
            spacing: Theme.dp(5)

            // r & s readout
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: viewportItem.selectedObject >= 0
                      ? "r:" + Math.round(viewportItem.selectedRot) + " s:" + viewportItem.selectedScale.toFixed(1)
                      : (viewportItem.isGameView ? "2.5D" : "3D")
                font.pixelSize: Theme.dp(10)
                font.weight: Font.DemiBold
                color: Theme.accentInk
            }

            // x, y, z readout
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: viewportItem.selectedObject >= 0
                      ? "x:" + viewportItem.selectedX.toFixed(1) + " y:" + viewportItem.selectedY.toFixed(1) + " z:" + viewportItem.selectedZ.toFixed(1)
                      : "x:" + viewportItem.cameraX.toFixed(1) + " y:" + viewportItem.cameraY.toFixed(1)
                font.pixelSize: Theme.dp(10)
                font.family: "monospace"
                color: Theme.textPrimary
            }

            // Step readout and minus/plus
            Row {
                anchors.verticalCenter: parent.verticalCenter
                spacing: Theme.dp(1)

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Step:" + viewportItem.navStep
                    font.pixelSize: Theme.dp(10)
                    color: Theme.textMuted
                }

                IconButton {
                    anchors.verticalCenter: parent.verticalCenter
                    iconName: "minus"
                    buttonSize: Theme.dp(30)
                    iconSize: Theme.dp(13)
                    onClicked: {
                        if (typeof screenOrientation !== "undefined" && screenOrientation)
                            screenOrientation.vibrateTouch(15)
                        viewportItem.cycleNavStep(-1)
                    }
                }

                IconButton {
                    anchors.verticalCenter: parent.verticalCenter
                    iconName: "plus"
                    buttonSize: Theme.dp(30)
                    iconSize: Theme.dp(13)
                    onClicked: {
                        if (typeof screenOrientation !== "undefined" && screenOrientation)
                            screenOrientation.vibrateTouch(15)
                        viewportItem.cycleNavStep(1)
                    }
                }
            }
        }
    }

    // ── Left Edge Quick Action Controls (Place / Back / Delete) ─────────────
    Column {
        id: leftEdgeControls
        anchors.left: parent.left
        anchors.top: coordsHud.bottom
        anchors.topMargin: Theme.dp(6)
        anchors.leftMargin: Theme.dp(6)
        spacing: Theme.dp(4)
        z: 12
        visible: root.controlsVisible && !root.outlinerOpen && !root.inAnyMeshEdit
        opacity: visible ? 1.0 : 0.0

        Behavior on opacity { NumberAnimation { duration: Theme.durFast } }

        Rectangle {
            width: Theme.dp(44)
            height: Theme.dp(24)
            radius: Theme.radiusSm
            color: Theme.surface1
            border.color: Theme.borderSubtle
            border.width: 1

            Text {
                anchors.centerIn: parent
                text: qsTr("Place")
                font.pixelSize: Theme.dp(10)
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }
            MouseArea {
                anchors.fill: parent
                onClicked: {
                    if (typeof screenOrientation !== "undefined" && screenOrientation)
                        screenOrientation.vibrateTouch(15)
                    placeObjectDialog.openDialog()
                }
            }
        }

        Rectangle {
            visible: viewportItem.selectedObject >= 0
            width: Theme.dp(44)
            height: Theme.dp(24)
            radius: Theme.radiusSm
            color: Theme.surface1
            border.color: Theme.borderSubtle
            border.width: 1

            Text {
                anchors.centerIn: parent
                text: qsTr("Clone")
                font.pixelSize: Theme.dp(10)
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }
            MouseArea {
                anchors.fill: parent
                onClicked: {
                    if (typeof screenOrientation !== "undefined" && screenOrientation)
                        screenOrientation.vibrateTouch(15)
                    viewportItem.placeCurrentObject()
                }
            }
        }

        Rectangle {
            width: Theme.dp(44)
            height: Theme.dp(24)
            radius: Theme.radiusSm
            color: Theme.surface1
            border.color: Theme.borderSubtle
            border.width: 1

            Text {
                anchors.centerIn: parent
                text: qsTr("Back")
                font.pixelSize: Theme.dp(10)
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }
            MouseArea {
                anchors.fill: parent
                onClicked: {
                    if (typeof screenOrientation !== "undefined" && screenOrientation)
                        screenOrientation.vibrateTouch(15)
                    viewportItem.deselectObject()
                }
            }
        }

        Rectangle {
            visible: viewportItem.selectedObject >= 0
            width: Theme.dp(44)
            height: Theme.dp(24)
            radius: Theme.radiusSm
            color: Theme.alpha(Theme.colorError, 0.20)
            border.color: Theme.alpha(Theme.colorError, 0.45)
            border.width: 1

            Text {
                anchors.centerIn: parent
                text: qsTr("Del")
                font.pixelSize: Theme.dp(10)
                font.weight: Font.DemiBold
                color: Theme.colorErrorBright
            }
            MouseArea {
                anchors.fill: parent
                onClicked: {
                    if (typeof screenOrientation !== "undefined" && screenOrientation)
                        screenOrientation.vibrateTouch(25)
                    viewportItem.deleteCurrentObject()
                }
            }
        }
    }

    // ── Right Edge Compact Navigation & D-Pad Controls ──────────────────────
    Column {
        id: rightEdgeControls
        anchors.right: parent.right
        anchors.top: leftHud.bottom
        anchors.topMargin: Theme.dp(6)
        anchors.rightMargin: Theme.dp(6)
        spacing: Theme.dp(4)
        z: 12
        visible: root.controlsVisible && !root.inspectorOpen && !root.inAnyMeshEdit
        opacity: visible ? 1.0 : 0.0

        Behavior on opacity { NumberAnimation { duration: Theme.durFast } }

        property int activeRotAxis: isPlanarMesh ? 2 : 1 // 0 = X (Pitch), 1 = Y (Yaw), 2 = Z (Roll)
        readonly property bool hasSelectedObject: (typeof viewportItem !== "undefined" && viewportItem)
                                                  ? (viewportItem.selectedObject >= 0)
                                                  : false
        readonly property bool isPlanarMesh: (typeof viewportItem !== "undefined" && viewportItem)
                                             ? (viewportItem.canMeshEdit || viewportItem.isSelectedWater)
                                             : false

        // Current angle in degrees for the active axis (or camera yaw if no object selected)
        readonly property real currentAngle: {
            if (!hasSelectedObject) return (typeof viewportItem !== "undefined" && viewportItem) ? viewportItem.cameraYaw : 0.0
            if (activeRotAxis === 0) return (typeof viewportItem !== "undefined" && viewportItem) ? viewportItem.selectedRotX : 0.0
            if (activeRotAxis === 1) return (typeof viewportItem !== "undefined" && viewportItem) ? viewportItem.selectedRotY : 0.0
            return (typeof viewportItem !== "undefined" && viewportItem) ? viewportItem.selectedRotZ : 0.0
        }

        // Active axis accent color
        readonly property color activeAxisColor: {
            if (!hasSelectedObject) return Theme.accentInk
            if (isPlanarMesh) return Theme.colorScene
            if (activeRotAxis === 0) return "#E4675F" // Pitch X (Red)
            if (activeRotAxis === 1) return "#4ED08A" // Yaw Y (Green)
            return "#64C3FF"                          // Roll Z (Blue)
        }

        onIsPlanarMeshChanged: {
            if (isPlanarMesh) activeRotAxis = 2
        }

        onHasSelectedObjectChanged: {
            if (isPlanarMesh) activeRotAxis = 2
            else if (hasSelectedObject && activeRotAxis === 2) activeRotAxis = 1
        }

        Timer {
            id: rotHoldTimer
            interval: 70
            repeat: true
            property real stepDeg: 0
            property int targetAxis: 2
            onTriggered: {
                if (rightEdgeControls.hasSelectedObject) {
                    viewportItem.rotateSelectedAxis(targetAxis, stepDeg)
                } else {
                    viewportItem.rotateSelectedZ(stepDeg)
                }
            }
        }

        function startRotHold(axis, deg) {
            if (typeof screenOrientation !== "undefined" && screenOrientation)
                screenOrientation.vibrateTouch(15)
            rotHoldTimer.targetAxis = axis
            rotHoldTimer.stepDeg = deg
            if (rightEdgeControls.hasSelectedObject) {
                viewportItem.rotateSelectedAxis(axis, deg)
            } else {
                viewportItem.rotateSelectedZ(deg)
            }
            rotHoldTimer.start()
        }

        function stopRotHold() {
            rotHoldTimer.stop()
        }

        // Row 1: Camera Mode & Frame
        Row {
            anchors.right: parent.right
            spacing: Theme.dp(4)

            Rectangle {
                width: Theme.dp(52)
                height: Theme.dp(24)
                radius: Theme.radiusPill
                color: viewportItem.isGameView ? Theme.alpha(Theme.accentInk, 0.25) : Theme.surface1
                border.color: viewportItem.isGameView ? Theme.accentInk : Theme.borderSubtle
                border.width: 1

                Text {
                    anchors.centerIn: parent
                    text: viewportItem.isGameView ? "2.5D" : "3D"
                    font.pixelSize: Theme.dp(10)
                    font.weight: Font.Bold
                    color: viewportItem.isGameView ? Theme.accentInk : Theme.textPrimary
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        if (typeof screenOrientation !== "undefined" && screenOrientation)
                            screenOrientation.vibrateTouch(15)
                        viewportItem.toggleCameraMode()
                    }
                }
            }

            Rectangle {
                width: Theme.dp(24)
                height: Theme.dp(24)
                radius: Theme.radiusSm
                color: Theme.surface1
                border.color: Theme.borderSubtle
                border.width: 1

                Icon {
                    anchors.centerIn: parent
                    name: "maximize"
                    size: Theme.dp(13)
                    color: Theme.textPrimary
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        if (typeof screenOrientation !== "undefined" && screenOrientation)
                            screenOrientation.vibrateTouch(15)
                        viewportItem.frameScene()
                    }
                }
            }
        }

        // Row 2: Precision Case-Based Uniform Rotation Module (114dp width)
        Column {
            anchors.right: parent.right
            width: Theme.dp(114)
            spacing: Theme.dp(3)

            // Sub-row A: Mode / Axis Badge
            // Case 1: 3D Model / Prop -> 3-way Segmented Buttons (X Pitch, Y Yaw, Z Roll)
            Row {
                visible: rightEdgeControls.hasSelectedObject && !rightEdgeControls.isPlanarMesh
                width: parent.width
                spacing: Theme.dp(3)

                Repeater {
                    model: [
                        { axis: 0, label: "X", name: "Pitch", col: "#E4675F" },
                        { axis: 1, label: "Y", name: "Yaw",   col: "#4ED08A" },
                        { axis: 2, label: "Z", name: "Roll",  col: "#64C3FF" }
                    ]
                    delegate: Rectangle {
                        width: Math.floor((Theme.dp(114) - Theme.dp(6)) / 3)
                        height: Theme.dp(22)
                        radius: Theme.radiusSm
                        color: rightEdgeControls.activeRotAxis === modelData.axis
                               ? Theme.alpha(modelData.col, 0.28)
                               : Theme.surface1
                        border.color: rightEdgeControls.activeRotAxis === modelData.axis
                                      ? modelData.col
                                      : Theme.borderSubtle
                        border.width: 1

                        Row {
                            anchors.centerIn: parent
                            spacing: Theme.dp(2)
                            Rectangle {
                                width: Theme.dp(5)
                                height: Theme.dp(5)
                                radius: width * 0.5
                                color: modelData.col
                            }
                            Text {
                                text: modelData.label
                                font.pixelSize: Theme.dp(9)
                                font.weight: Font.Bold
                                color: rightEdgeControls.activeRotAxis === modelData.axis ? modelData.col : Theme.textPrimary
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                if (typeof screenOrientation !== "undefined" && screenOrientation)
                                    screenOrientation.vibrateTouch(12)
                                rightEdgeControls.activeRotAxis = modelData.axis
                            }
                        }
                    }
                }
            }

            // Case 2: 2D Planar Mesh (GroundMesh / WaterMesh) -> Planar Roll Badge
            Rectangle {
                visible: rightEdgeControls.hasSelectedObject && rightEdgeControls.isPlanarMesh
                width: parent.width
                height: Theme.dp(20)
                radius: Theme.radiusSm
                color: Theme.alpha(Theme.colorScene, 0.15)
                border.color: Theme.alpha(Theme.colorScene, 0.40)
                border.width: 1

                Row {
                    anchors.centerIn: parent
                    spacing: Theme.dp(4)
                    Rectangle {
                        width: Theme.dp(6)
                        height: Theme.dp(6)
                        radius: width * 0.5
                        color: Theme.colorScene
                    }
                    Text {
                        text: qsTr("Roll · Z (Planar)")
                        font.pixelSize: Theme.dp(9)
                        font.weight: Font.DemiBold
                        color: Theme.colorScene
                    }
                }
            }

            // Case 3: No Selection -> Camera Yaw Badge
            Rectangle {
                visible: !rightEdgeControls.hasSelectedObject
                width: parent.width
                height: Theme.dp(20)
                radius: Theme.radiusSm
                color: Theme.alpha(Theme.accentInk, 0.15)
                border.color: Theme.alpha(Theme.accentInk, 0.40)
                border.width: 1

                Row {
                    anchors.centerIn: parent
                    spacing: Theme.dp(4)
                    Icon {
                        name: "camera"
                        size: Theme.dp(11)
                        color: Theme.accentInk
                    }
                    Text {
                        text: qsTr("Camera Orbit")
                        font.pixelSize: Theme.dp(9)
                        font.weight: Font.DemiBold
                        color: Theme.accentInk
                    }
                }
            }

            // Sub-row B: Stepper & Live Angle Scrub Jogger
            Row {
                width: parent.width
                spacing: Theme.dp(3)

                // Rotate CCW / -15 deg button
                Rectangle {
                    width: Theme.dp(34)
                    height: Theme.dp(30)
                    radius: Theme.radiusSm
                    color: Theme.surface1
                    border.color: Theme.borderSubtle
                    border.width: 1

                    Icon {
                        anchors.centerIn: parent
                        name: "rotate-ccw"
                        size: Theme.dp(14)
                        color: Theme.textPrimary
                    }

                    MouseArea {
                        anchors.fill: parent
                        preventStealing: true
                        onPressed: rightEdgeControls.startRotHold(rightEdgeControls.activeRotAxis, -15.0)
                        onReleased: rightEdgeControls.stopRotHold()
                        onCanceled: rightEdgeControls.stopRotHold()
                    }
                }

                // Center Live Angle Readout & Scrub Jogger
                Rectangle {
                    width: Theme.dp(40)
                    height: Theme.dp(30)
                    radius: Theme.radiusSm
                    color: Theme.surface1
                    border.color: rightEdgeControls.activeAxisColor
                    border.width: 1

                    Column {
                        anchors.centerIn: parent
                        spacing: 0
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: (rightEdgeControls.currentAngle > 0 ? "+" : "") + Math.round(rightEdgeControls.currentAngle) + "°"
                            font.pixelSize: Theme.dp(10)
                            font.weight: Font.Bold
                            color: Theme.textPrimary
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: !rightEdgeControls.hasSelectedObject ? "Yaw"
                                  : (rightEdgeControls.activeRotAxis === 0 ? "Pitch"
                                  : (rightEdgeControls.activeRotAxis === 1 ? "Yaw" : "Roll"))
                            font.pixelSize: Theme.dp(7)
                            font.weight: Font.DemiBold
                            color: rightEdgeControls.activeAxisColor
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        preventStealing: true
                        property real startX: 0
                        property real startAngle: 0
                        property bool scrubbing: false

                        onPressed: (mouse) => {
                            startX = mouse.x
                            startAngle = rightEdgeControls.currentAngle
                            scrubbing = false
                        }

                        onPositionChanged: (mouse) => {
                            var dx = mouse.x - startX
                            if (Math.abs(dx) > 3 || scrubbing) {
                                scrubbing = true
                                var newAngle = startAngle + dx * 0.75
                                if (rightEdgeControls.hasSelectedObject) {
                                    viewportItem.setSelectedRotationAngle(rightEdgeControls.activeRotAxis, newAngle)
                                } else {
                                    viewportItem.rotateSelectedZ(dx * 0.5)
                                }
                            }
                        }

                        onClicked: {
                            if (!scrubbing) {
                                if (typeof screenOrientation !== "undefined" && screenOrientation)
                                    screenOrientation.vibrateTouch(18)
                                if (rightEdgeControls.hasSelectedObject) {
                                    viewportItem.setSelectedRotationAngle(rightEdgeControls.activeRotAxis, 0.0)
                                } else {
                                    viewportItem.setCameraPreset("front")
                                }
                            }
                        }
                    }
                }

                // Rotate CW / +15 deg button
                Rectangle {
                    width: Theme.dp(34)
                    height: Theme.dp(30)
                    radius: Theme.radiusSm
                    color: Theme.surface1
                    border.color: Theme.borderSubtle
                    border.width: 1

                    Icon {
                        anchors.centerIn: parent
                        name: "rotate"
                        size: Theme.dp(14)
                        color: Theme.textPrimary
                    }

                    MouseArea {
                        anchors.fill: parent
                        preventStealing: true
                        onPressed: rightEdgeControls.startRotHold(rightEdgeControls.activeRotAxis, 15.0)
                        onReleased: rightEdgeControls.stopRotHold()
                        onCanceled: rightEdgeControls.stopRotHold()
                    }
                }
            }

            // Sub-row C: Quick Action Buttons (180°, 45°, 0° - Zero emojis)
            Row {
                width: parent.width
                spacing: Theme.dp(3)

                // Flip 180°
                Rectangle {
                    width: Math.floor((Theme.dp(114) - Theme.dp(6)) / 3)
                    height: Theme.dp(20)
                    radius: Theme.radiusSm
                    color: Theme.surface1
                    border.color: Theme.borderSubtle
                    border.width: 1

                    Text {
                        anchors.centerIn: parent
                        text: "180°"
                        font.pixelSize: Theme.dp(9)
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            if (typeof screenOrientation !== "undefined" && screenOrientation)
                                screenOrientation.vibrateTouch(15)
                            if (rightEdgeControls.hasSelectedObject) {
                                viewportItem.rotateSelectedAxis(rightEdgeControls.activeRotAxis, 180.0)
                            } else {
                                viewportItem.rotateSelectedZ(180.0)
                            }
                        }
                    }
                }

                // Snap 45°
                Rectangle {
                    width: Math.floor((Theme.dp(114) - Theme.dp(6)) / 3)
                    height: Theme.dp(20)
                    radius: Theme.radiusSm
                    color: Theme.surface1
                    border.color: Theme.borderSubtle
                    border.width: 1

                    Text {
                        anchors.centerIn: parent
                        text: "45°"
                        font.pixelSize: Theme.dp(9)
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            if (typeof screenOrientation !== "undefined" && screenOrientation)
                                screenOrientation.vibrateTouch(15)
                            var cur = rightEdgeControls.currentAngle
                            var snapped = Math.round(cur / 45.0) * 45.0
                            if (rightEdgeControls.hasSelectedObject) {
                                viewportItem.setSelectedRotationAngle(rightEdgeControls.activeRotAxis, snapped)
                            } else {
                                viewportItem.rotateSelectedZ(snapped - cur)
                            }
                        }
                    }
                }

                // Reset 0°
                Rectangle {
                    width: Math.floor((Theme.dp(114) - Theme.dp(6)) / 3)
                    height: Theme.dp(20)
                    radius: Theme.radiusSm
                    color: Theme.surface1
                    border.color: Theme.borderSubtle
                    border.width: 1

                    Text {
                        anchors.centerIn: parent
                        text: "0°"
                        font.pixelSize: Theme.dp(9)
                        font.weight: Font.DemiBold
                        color: rightEdgeControls.activeAxisColor
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            if (typeof screenOrientation !== "undefined" && screenOrientation)
                                screenOrientation.vibrateTouch(20)
                            if (rightEdgeControls.hasSelectedObject) {
                                viewportItem.setSelectedRotationAngle(rightEdgeControls.activeRotAxis, 0.0)
                            } else {
                                viewportItem.setCameraPreset("front")
                            }
                        }
                    }
                }
            }
        }

        // Row 3: Z-Depth Nudge (Enlarged 36x34dp touch targets)
        Row {
            anchors.right: parent.right
            spacing: Theme.dp(4)

            Rectangle {
                width: Theme.dp(36)
                height: Theme.dp(34)
                radius: Theme.radiusSm
                color: Theme.surface1
                border.color: Theme.borderSubtle
                border.width: 1

                Row {
                    anchors.centerIn: parent
                    spacing: 1
                    Text {
                        text: "Z"
                        font.pixelSize: Theme.dp(11)
                        font.weight: Font.Bold
                        color: Theme.colorModel
                    }
                    Icon {
                        name: "chevron-up"
                        size: Theme.dp(12)
                        color: Theme.colorModel
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    preventStealing: true
                    onClicked: {
                        if (typeof screenOrientation !== "undefined" && screenOrientation)
                            screenOrientation.vibrateTouch(15)
                        viewportItem.nudgeSelectedCoord(2, viewportItem.navStep)
                    }
                }
            }

            Rectangle {
                width: Theme.dp(36)
                height: Theme.dp(34)
                radius: Theme.radiusSm
                color: Theme.surface1
                border.color: Theme.borderSubtle
                border.width: 1

                Row {
                    anchors.centerIn: parent
                    spacing: 1
                    Text {
                        text: "Z"
                        font.pixelSize: Theme.dp(11)
                        font.weight: Font.Bold
                        color: Theme.colorModel
                    }
                    Icon {
                        name: "chevron-down"
                        size: Theme.dp(12)
                        color: Theme.colorModel
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    preventStealing: true
                    onClicked: {
                        if (typeof screenOrientation !== "undefined" && screenOrientation)
                            screenOrientation.vibrateTouch(15)
                        viewportItem.nudgeSelectedCoord(2, -viewportItem.navStep)
                    }
                }
            }
        }

        // Precision D-Pad Grid (Enlarged 114x114dp comfortable mobile controller)
        Item {
            anchors.right: parent.right
            width: Theme.dp(114)
            height: Theme.dp(114)

            // Up
            Rectangle {
                anchors.top: parent.top
                anchors.horizontalCenter: parent.horizontalCenter
                width: Theme.dp(38)
                height: Theme.dp(36)
                radius: Theme.radiusSm
                color: Theme.surface1
                border.color: Theme.borderSubtle
                border.width: 1

                Icon {
                    anchors.centerIn: parent
                    name: "chevron-up"
                    size: Theme.dp(18)
                    color: Theme.textPrimary
                }
                MouseArea {
                    anchors.fill: parent
                    preventStealing: true
                    onClicked: {
                        if (typeof screenOrientation !== "undefined" && screenOrientation)
                            screenOrientation.vibrateTouch(15)
                        viewportItem.nudgeSelectedCoord(1, viewportItem.navStep)
                    }
                }
            }

            // Left
            Rectangle {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                width: Theme.dp(36)
                height: Theme.dp(38)
                radius: Theme.radiusSm
                color: Theme.surface1
                border.color: Theme.borderSubtle
                border.width: 1

                Icon {
                    anchors.centerIn: parent
                    name: "chevron-left"
                    size: Theme.dp(18)
                    color: Theme.textPrimary
                }
                MouseArea {
                    anchors.fill: parent
                    preventStealing: true
                    onClicked: {
                        if (typeof screenOrientation !== "undefined" && screenOrientation)
                            screenOrientation.vibrateTouch(15)
                        viewportItem.nudgeSelectedCoord(0, -viewportItem.navStep)
                    }
                }
            }

            // Center: Nav Step Indicator & Hybrid Continuous Translation Joystick
            Rectangle {
                id: centerStepBtn
                anchors.centerIn: parent
                width: Theme.dp(36)
                height: Theme.dp(36)
                radius: Theme.radiusSm
                color: isTranslating ? Theme.alpha(Theme.accentInk, 0.45) : Theme.surface1
                border.color: isTranslating ? "#ffffff" : Theme.alpha(Theme.accentInk, 0.7)
                border.width: isTranslating ? 2.0 : 1.5

                property bool isTranslating: false

                Column {
                    anchors.centerIn: parent
                    spacing: 0
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "" + viewportItem.navStep
                        font.pixelSize: Theme.dp(11)
                        font.weight: Font.Bold
                        color: centerStepBtn.isTranslating ? "#ffffff" : Theme.accentInk
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: centerStepBtn.isTranslating ? "drag" : "step"
                        font.pixelSize: Theme.dp(7)
                        color: centerStepBtn.isTranslating ? "#ffffff" : Theme.textMuted
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    preventStealing: true
                    property real pressStartX: 0
                    property real pressStartY: 0
                    property real totalDist: 0

                    onPressed: (mouse) => {
                        pressStartX = mouse.x
                        pressStartY = mouse.y
                        totalDist = 0
                        centerStepBtn.isTranslating = false
                    }

                    onPositionChanged: (mouse) => {
                        var dx = mouse.x - pressStartX
                        var dy = mouse.y - pressStartY
                        var dist = Math.hypot(dx, dy)
                        totalDist += dist
                        if (dist > 3 || centerStepBtn.isTranslating) {
                            centerStepBtn.isTranslating = true
                            var dragScale = viewportItem.navStep * 0.22
                            viewportItem.dragSelected(dx * dragScale, -dy * dragScale, 0)
                            pressStartX = mouse.x
                            pressStartY = mouse.y
                        }
                    }

                    onReleased: {
                        if (centerStepBtn.isTranslating) {
                            viewportItem.finishDrag()
                            centerStepBtn.isTranslating = false
                        }
                    }

                    onCanceled: {
                        if (centerStepBtn.isTranslating) {
                            viewportItem.finishDrag()
                            centerStepBtn.isTranslating = false
                        }
                    }

                    onClicked: {
                        if (totalDist < 10 && !centerStepBtn.isTranslating) {
                            if (typeof screenOrientation !== "undefined" && screenOrientation)
                                screenOrientation.vibrateTouch(20)
                            viewportItem.cycleNavStep(1)
                        }
                    }

                    onPressAndHold: {
                        if (totalDist < 10 && !centerStepBtn.isTranslating) {
                            if (typeof screenOrientation !== "undefined" && screenOrientation)
                                screenOrientation.vibrateTouch(35)
                            viewportItem.cycleNavStep(-1)
                        }
                    }
                }
            }

            // Right
            Rectangle {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: Theme.dp(36)
                height: Theme.dp(38)
                radius: Theme.radiusSm
                color: Theme.surface1
                border.color: Theme.borderSubtle
                border.width: 1

                Icon {
                    anchors.centerIn: parent
                    name: "chevron-right"
                    size: Theme.dp(18)
                    color: Theme.textPrimary
                }
                MouseArea {
                    anchors.fill: parent
                    preventStealing: true
                    onClicked: {
                        if (typeof screenOrientation !== "undefined" && screenOrientation)
                            screenOrientation.vibrateTouch(15)
                        viewportItem.nudgeSelectedCoord(0, viewportItem.navStep)
                    }
                }
            }

            // Down
            Rectangle {
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                width: Theme.dp(38)
                height: Theme.dp(36)
                radius: Theme.radiusSm
                color: Theme.surface1
                border.color: Theme.borderSubtle
                border.width: 1

                Icon {
                    anchors.centerIn: parent
                    name: "chevron-down"
                    size: Theme.dp(18)
                    color: Theme.textPrimary
                }
                MouseArea {
                    anchors.fill: parent
                    preventStealing: true
                    onClicked: {
                        if (typeof screenOrientation !== "undefined" && screenOrientation)
                            screenOrientation.vibrateTouch(15)
                        viewportItem.nudgeSelectedCoord(1, -viewportItem.navStep)
                    }
                }
            }
        }
    }

    // ── The console: two pads with the gizmo pad between them ─────────────
    // Anchored to the bottom and centred as one unit, so the pads sit exactly
    // where the thumbs already rest in landscape and the middle of the screen
    // stays clear for the scene.
    // NOTE: the id must NOT be `console` — that is a global JavaScript object
    // and QML rejects the file with "ID illegally masks global JavaScript
    // property", taking the whole studio down at load time.
    // ── Floating Bottom Controls (100% full-bleed scene underneath) ─────────
    Item {
        id: controlDeck
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: root.consoleHeight
        z: 11
        // The style bar takes the deck's place while it is open, so the two
        // never stack up and eat twice the height.
        visible: root.controlsVisible && root.studioFits && !root.inAnyMeshEdit && !root.styleBarOpen

        // Left Thumbstick (Pan / Move Camera)
        NavPad {
            id: movePad
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            anchors.leftMargin: Theme.dp(12)
            anchors.bottomMargin: Theme.dp(10)
            width: Theme.dp(84)
            height: Theme.dp(84)
            navMode: 0
            allowModeToggle: false
            showModeHint: false

            function updateMovement() {
                if (!viewportItem.isPlaying)
                    return
                viewportItem.setGameControl(1, pressed && vecX < -0.2)
                viewportItem.setGameControl(2, pressed && vecX > 0.2)
            }

            onVecXChanged: updateMovement()
            onPressedChanged: updateMovement()
            onPanRequested: (vx, vy) => {
                if (!viewportItem.isSimulating)
                    viewportItem.panCamera(vx, vy)
            }
            onDollyRequested: (fwd, strafe) => {
                if (!viewportItem.isSimulating)
                    viewportItem.dollyCamera(fwd, strafe)
            }
        }

        // Center Floating Gizmo Mode & Simulation Pill (Small, icons only)
        GlassmorphicOverlay {
            id: centerGizmoBar
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: Theme.dp(10)
            height: Theme.dp(36)
            width: gizmoRow.implicitWidth + Theme.dp(12)
            visible: !root.inAnyMeshEdit
            onWidthChanged: updateExclusionTimer.restart()

            Row {
                id: gizmoRow
                anchors.centerIn: parent
                spacing: Theme.dp(4)

                Repeater {
                    model: root.gizmoModes

                    delegate: Rectangle {
                        width: Theme.dp(36)
                        height: Theme.dp(28)
                        radius: Theme.radiusSm
                        color: viewportItem.gizmoMode === modelData.mode
                               ? Theme.alpha(Theme.accentInk, 0.28)
                               : Theme.alpha(Theme.surface2, 0.65)
                        border.color: viewportItem.gizmoMode === modelData.mode
                                      ? Theme.accentInk
                                      : Theme.borderSubtle
                        border.width: 1

                        Icon {
                            anchors.centerIn: parent
                            name: modelData.icon
                            size: Theme.dp(15)
                            color: viewportItem.gizmoMode === modelData.mode
                                   ? Theme.accentInk : Theme.textMuted
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                if (typeof screenOrientation !== "undefined" && screenOrientation)
                                    screenOrientation.vibrateTouch(15)
                                viewportItem.gizmoMode = modelData.mode
                            }
                        }
                    }
                }

                // Divider before Play Screen simulation controls
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: !root.isModel
                    width: 1
                    height: Theme.dp(20)
                    color: Theme.borderSubtle
                }

                // Play Screen: icon-only Play / Pause simulation toggle
                Rectangle {
                    id: playScreenButton
                    visible: !root.isModel
                    width: Theme.dp(36)
                    height: Theme.dp(28)
                    radius: Theme.radiusSm
                    color: viewportItem.isPlaying
                           ? Theme.alpha(Theme.colorSuccess, 0.25)
                           : (viewportItem.isSimulating
                              ? Theme.alpha(Theme.colorWarning, 0.25)
                              : Theme.alpha(Theme.surface2, 0.65))
                    border.color: viewportItem.isPlaying
                                  ? Theme.colorSuccess
                                  : (viewportItem.isSimulating
                                     ? Theme.colorWarning
                                     : Theme.borderSubtle)
                    border.width: 1

                    Icon {
                        anchors.centerIn: parent
                        name: viewportItem.isPlaying ? "pause" : "play"
                        filled: !viewportItem.isPlaying
                        size: Theme.dp(15)
                        color: viewportItem.isPlaying
                               ? Theme.colorSuccess
                               : (viewportItem.isSimulating
                                  ? Theme.colorWarning
                                  : Theme.textMuted)
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            if (typeof screenOrientation !== "undefined" && screenOrientation)
                                screenOrientation.vibrateTouch(15)
                            viewportItem.togglePlay()
                        }
                    }
                }

                // Stop simulation button (visible only while simulating)
                Rectangle {
                    id: stopScreenButton
                    visible: !root.isModel && viewportItem.isSimulating
                    width: Theme.dp(36)
                    height: Theme.dp(28)
                    radius: Theme.radiusSm
                    color: Theme.alpha(Theme.colorError, 0.25)
                    border.color: Theme.colorErrorBright
                    border.width: 1

                    Icon {
                        anchors.centerIn: parent
                        name: "stop"
                        filled: true
                        size: Theme.dp(14)
                        color: Theme.colorErrorBright
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            if (typeof screenOrientation !== "undefined" && screenOrientation)
                                screenOrientation.vibrateTouch(15)
                            viewportItem.stop()
                        }
                    }
                }
            }
        }

        // Right Thumbstick (Fly / Dolly Camera)
        NavPad {
            id: flyPad
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.rightMargin: Theme.dp(12)
            anchors.bottomMargin: Theme.dp(10)
            width: Theme.dp(84)
            height: Theme.dp(84)
            navMode: 1
            allowModeToggle: false
            showModeHint: false

            visible: !viewportItem.isSimulating
            onPanRequested: (vx, vy) => viewportItem.panCamera(vx, vy)
            onDollyRequested: (fwd, strafe) => viewportItem.dollyCamera(fwd, strafe)
        }

        Button {
            anchors.fill: flyPad
            visible: viewportItem.isSimulating
            enabled: viewportItem.isPlaying
            text: qsTr("Jump")
            onPressed: viewportItem.setGameControl(3, true)
            onReleased: viewportItem.setGameControl(3, false)
            onCanceled: viewportItem.setGameControl(3, false)
        }
    }

    // ── Outliner (left, full height, over the live viewport) ──────────────
    HierarchyDrawer {
        id: hierarchyDrawer
        y: 0
        height: root.height
        width: Math.min(Theme.dp(300), root.width * 0.38)
        host: viewportItem
        open: root.outlinerOpen
        x: root.outlinerOpen ? 0 : -width - Theme.dp(4)
        z: 22

        Behavior on x { NumberAnimation { duration: Theme.durSlow; easing.type: Easing.OutCubic } }

        onCloseRequested: root.outlinerOpen = false
        onObjectSelected: (i) => viewportItem.selectObject(i)
        onObjectVisibilityToggled: (i) => viewportItem.toggleObjectVisibility(i)
        onObjectFocusRequested: (i) => viewportItem.focusObject(i)
        onObjectDeleteRequested: (i) => viewportItem.deleteObject(i)
        onAddObjectRequested: {
            root.outlinerOpen = false
            placeObjectDialog.openDialog()
        }
    }

    // Scrim behind whichever dock is open, so the 3D scene stays visible but
    // visibly inactive, and a tap outside closes the dock.
    Rectangle {
        anchors.fill: parent
        z: 21
        visible: root.outlinerOpen || root.inspectorOpen
        color: "#000000"
        opacity: visible ? 0.30 : 0.0

        Behavior on opacity { NumberAnimation { duration: Theme.durMed } }

        MouseArea {
            anchors.fill: parent
            onClicked: {
                root.outlinerOpen = false
                root.inspectorOpen = false
                root.inspectorMaximized = false
            }
        }
    }

    // ── Inspector (right, full height, over the live viewport) ────────────
    InspectorPanel {
        id: inspectorPanel
        y: 0
        height: root.height
        host: viewportItem
        maximized: root.inspectorMaximized
        x: root.inspectorOpen ? root.width - width : root.width + Theme.dp(4)
        z: 23

        Behavior on x { NumberAnimation { duration: Theme.durSlow; easing.type: Easing.OutCubic } }

        onMaximizeRequested: (value) => root.inspectorMaximized = value
        onAddObjectRequested: placeObjectDialog.openDialog()

        onOpenWaterStudioRequested: {
            root.inspectorOpen = false
            root.waterStudioOpen = true
        }

        onCloseRequested: {
            root.inspectorOpen = false
            root.inspectorMaximized = false
        }
    }

    // ── WaterMesh / Fluid Studio Panel (right dock over the live viewport) ───
    WaterMeshStudioPanel {
        id: waterStudioPanel
        host: viewportItem
        open: root.waterStudioOpen && viewportItem.isSelectedWater
        dockWidth: Math.min(Theme.dp(340), root.width * 0.85)
        onCloseRequested: root.waterStudioOpen = false
    }

    // ── Overflow menu: the long tail of viewport controls ─────────────────
    BottomSheet {
        id: viewportMenu
        title: qsTr("Viewport")
        peekHeight: Math.min(Theme.dp(320), root.height * 0.78)
        expandedHeight: root.height * 0.9
        z: 40
        onIsOpenChanged: updateExclusionTimer.restart()

        Flickable {
            anchors.fill: parent
            anchors.leftMargin: Theme.dp(Theme.paddingScreen)
            anchors.rightMargin: Theme.dp(Theme.paddingScreen)
            contentWidth: width
            contentHeight: viewportActions.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            clip: true
            ScrollBar.vertical: ScrollBar {}

            Column {
                id: viewportActions
                width: parent.width
                spacing: Theme.dp(Theme.spacingSm)

            MenuRow {
                width: parent.width
                visible: !root.isModel && typeof rubyFileModel !== "undefined" && rubyFileModel && rubyFileModel.playInGameAvailable
                iconName: "play"
                text: qsTr("Play Scene in Game")
                onClicked: {
                    viewportMenu.close()
                    if (typeof rubyFileModel !== "undefined" && rubyFileModel) {
                        rubyFileModel.startSceneInGame(root.scenePath)
                    }
                }
            }

            FieldLabel { text: qsTr("Viewport lighting"); visible: viewportItem.supportsLightingModes }
            Repeater {
                model: viewportItem.supportsLightingModes ? [
                    { label: qsTr("Pro Vanilla"), mode: 0 },
                    { label: qsTr("Studio Lighting"), mode: 2 },
                    { label: qsTr("Full Bright"), mode: 1 }
                ] : []
                MenuRow {
                    required property var modelData
                    width: parent.width
                    iconName: viewportItem.lightingMode === modelData.mode ? "check" : "eye"
                    text: modelData.label
                    onClicked: {
                        viewportItem.lightingMode = modelData.mode
                        viewportMenu.close()
                    }
                }
            }

            FieldLabel { text: qsTr("Camera") }

            Row {
                width: parent.width
                spacing: Theme.dp(Theme.spacingSm)

                Repeater {
                    model: [
                        { name: qsTr("Iso"),   key: "iso"   },
                        { name: qsTr("Top"),   key: "top"   },
                        { name: qsTr("Front"), key: "front" },
                        { name: qsTr("Side"),  key: "side"  }
                    ]

                    delegate: Chip {
                        width: (viewportMenu.width - Theme.dp(Theme.paddingScreen) * 2
                                - Theme.dp(Theme.spacingSm) * 3) / 4
                        text: modelData.name
                        iconName: "camera"
                        onClicked: {
                            viewportItem.setCameraPreset(modelData.key)
                            viewportMenu.close()
                        }
                    }
                }
            }

            MenuRow {
                width: parent.width
                iconName: "zoom-in"
                text: qsTr("Dolly in")
                onClicked: viewportItem.dollyCamera(1.0, 0.0)
            }

            MenuRow {
                width: parent.width
                iconName: "zoom-out"
                text: qsTr("Dolly out")
                onClicked: viewportItem.dollyCamera(-1.0, 0.0)
            }

            MenuRow {
                width: parent.width
                iconName: "refresh"
                text: qsTr("Reset camera")
                onClicked: {
                    viewportItem.resetCamera()
                    viewportMenu.close()
                }
            }

            MenuRow {
                width: parent.width
                iconName: "target"
                text: qsTr("Frame selected object")
                enabled: viewportItem.selectedObject >= 0
                onClicked: {
                    viewportItem.focusObject(viewportItem.selectedObject)
                    viewportMenu.close()
                }
            }

            MenuRow {
                width: parent.width
                visible: !root.isModel
                iconName: "plus"
                text: qsTr("Place / Import object...")
                onClicked: {
                    viewportMenu.close()
                    placeObjectDialog.openDialog()
                }
            }

            MenuRow {
                width: parent.width
                visible: !root.isModel
                iconName: "copy"
                text: qsTr("Duplicate selected object")
                enabled: viewportItem.selectedObject >= 0
                onClicked: {
                    viewportItem.duplicateObject(viewportItem.selectedObject)
                    viewportMenu.close()
                }
            }

            MenuRow {
                width: parent.width
                visible: !root.isModel
                iconName: "trash"
                danger: true
                text: qsTr("Delete selected object")
                enabled: viewportItem.selectedObject >= 0
                onClicked: {
                    viewportItem.deleteObject(viewportItem.selectedObject)
                    viewportMenu.close()
                }
            }

            FieldLabel { text: qsTr("Tools & Scripts") }

            MenuRow {
                width: parent.width
                iconName: "file-text"
                text: qsTr("Open File in Code Editor")
                onClicked: {
                    viewportMenu.close()
                    if (typeof screenOrientation !== "undefined" && screenOrientation)
                        screenOrientation.lockPortrait()
                    if (typeof androidContext !== "undefined" && androidContext)
                        androidContext.lockPortrait()
                    root.openScriptRequested(root.scenePath)
                }
            }

            MenuRow {
                width: parent.width
                visible: !root.isModel
                iconName: "braces"
                text: qsTr("Extract Embedded Lua Script")
                onClicked: {
                    viewportMenu.close()
                    if (typeof rubyFileModel !== "undefined" && rubyFileModel) {
                        var extracted = rubyFileModel.extractLuaFromScene(root.scenePath)
                        if (extracted && extracted.length > 0) {
                            if (typeof screenOrientation !== "undefined" && screenOrientation)
                                screenOrientation.lockPortrait()
                            if (typeof androidContext !== "undefined" && androidContext)
                                androidContext.lockPortrait()
                            root.openScriptRequested(extracted)
                        }
                    }
                }
            }

            Column {
                width: parent.width
                visible: root.isModel
                spacing: Theme.dp(Theme.spacingXs)

                FieldLabel { text: qsTr("Model Information") }

                Text {
                    text: qsTr("File: %1").arg(root.sceneName)
                    font.pixelSize: Theme.dp(Theme.fontSm)
                    color: Theme.textSecondary
                }
                Text {
                    text: qsTr("Meshes: %1 · Vertices: %2 · Triangles: %3")
                          .arg(viewportItem.meshCount)
                          .arg(viewportItem.vertexCount)
                          .arg(viewportItem.triangleCount)
                    font.pixelSize: Theme.dp(Theme.fontSm)
                    color: Theme.textSecondary
                }
                Text {
                    visible: viewportItem.frameCount > 1
                    text: qsTr("Animation frames: %1").arg(viewportItem.frameCount)
                    font.pixelSize: Theme.dp(Theme.fontSm)
                    color: Theme.accentInk
                }
            }
            }
        }
    }

    // ── Model animation playback bar (only visible when viewing an animated POD) ──
    GlassmorphicOverlay {
        id: animBar
        visible: root.isModel && viewportItem.frameCount > 1
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: controlDeck.top
        anchors.bottomMargin: Theme.dp(Theme.spacingSm)
        height: Theme.dp(40)
        width: Math.min(root.width * 0.65, Theme.dp(380))
        z: 15

        property bool isPlaying: false

        Timer {
            id: animTimer
            interval: 33 // ~30 fps
            running: animBar.visible && animBar.isPlaying
            repeat: true
            onTriggered: {
                var next = viewportItem.frame + 1.0
                if (next >= viewportItem.frameCount) next = 0.0
                viewportItem.frame = next
            }
        }

        Row {
            anchors.fill: parent
            anchors.leftMargin: Theme.dp(Theme.spacingSm)
            anchors.rightMargin: Theme.dp(Theme.spacingSm)
            spacing: Theme.dp(Theme.spacingSm)

            IconButton {
                anchors.verticalCenter: parent.verticalCenter
                iconName: animBar.isPlaying ? "pause" : "play"
                buttonSize: Theme.dp(30)
                iconSize: Theme.dp(15)
                onClicked: animBar.isPlaying = !animBar.isPlaying
            }

            Slider {
                id: frameSlider
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - Theme.dp(30) - Theme.dp(60) - Theme.dp(Theme.spacingSm) * 2
                from: 0
                to: (viewportItem && typeof viewportItem.frameCount !== "undefined") ? Math.max(1, viewportItem.frameCount - 1) : 1
                value: (viewportItem && typeof viewportItem.frame !== "undefined") ? viewportItem.frame : 0
                onMoved: {
                    if (viewportItem && typeof viewportItem.frame !== "undefined") {
                        viewportItem.frame = value
                    }
                }
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: ((viewportItem && typeof viewportItem.frame !== "undefined") ? Math.round(viewportItem.frame) : 0) + "/" + ((viewportItem && typeof viewportItem.frameCount !== "undefined") ? Math.max(0, viewportItem.frameCount - 1) : 0)
                font.pixelSize: Theme.dp(Theme.fontXs)
                color: Theme.textMuted
            }
        }
    }

    // ── Toast ──────────────────────────────────────────────────────────────
    Rectangle {
        id: toast
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: controlDeck.top
        anchors.bottomMargin: Theme.dp(Theme.spacingMd)
        width: toastRow.implicitWidth + Theme.dp(Theme.spacingLg) * 2
        height: Theme.dp(36)
        radius: Theme.radiusPill
        color: root.toastIsError ? Theme.alpha(Theme.colorError, 0.92) : Theme.alpha(Theme.surface3, 0.94)
        border.color: root.toastIsError ? Theme.alpha(Theme.colorErrorBright, 0.6) : Theme.borderStrong
        border.width: 1
        z: 30
        visible: opacity > 0.0
        opacity: root.toastText.length > 0 ? 1.0 : 0.0

        Behavior on opacity { NumberAnimation { duration: Theme.durFast } }

        Row {
            id: toastRow
            anchors.centerIn: parent
            spacing: Theme.dp(6)

            Icon {
                anchors.verticalCenter: parent.verticalCenter
                name: root.toastIsError ? "alert" : "check-circle"
                size: Theme.dp(Theme.iconSm)
                color: root.toastIsError ? "#FFFFFF" : Theme.colorSuccessBright
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: root.toastText
                font.pixelSize: Theme.dp(Theme.fontSm)
                color: Theme.textPrimary
            }
        }
    }

    // ── Unsaved Scene Changes Popup ─────────────────────────────────────────
    Popup {
        id: unsavedSceneDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(parent ? parent.width - Theme.dp(48) : Theme.dp(340), Theme.dp(380))
        modal: true
        focus: true
        closePolicy: Popup.CloseOnEscape
        padding: Theme.dp(Theme.spacingLg)

        Overlay.modal: Rectangle { color: "#B3000000" }

        background: Rectangle {
            radius: Theme.radiusCard
            color: Theme.surface1
            border.color: Theme.border
            border.width: 1
        }

        Column {
            width: parent.width
            spacing: Theme.dp(Theme.spacingMd)

            Row {
                spacing: Theme.dp(Theme.spacingSm)
                Rectangle {
                    width: Theme.dp(32)
                    height: Theme.dp(32)
                    radius: Theme.radiusSm
                    color: Theme.alpha(Theme.colorWarning, 0.25)
                    border.color: Theme.colorWarning
                    border.width: 1
                    anchors.verticalCenter: parent.verticalCenter
                    Icon {
                        anchors.centerIn: parent
                        name: "alert"
                        size: Theme.dp(16)
                        color: Theme.colorWarning
                    }
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Unsaved Changes")
                    font.pixelSize: Theme.dp(Theme.fontLg)
                    font.weight: Font.Bold
                    color: Theme.textPrimary
                }
            }

            Text {
                width: parent.width
                text: qsTr("You have unsaved changes in this scene. Would you like to save before opening the FileRift code editor?")
                font.pixelSize: Theme.dp(Theme.fontSm)
                color: Theme.textSecondary
                wrapMode: Text.WordWrap
            }

            Row {
                anchors.right: parent.right
                spacing: Theme.dp(Theme.spacingSm)

                Button {
                    text: qsTr("Cancel")
                    flat: true
                    onClicked: unsavedSceneDialog.close()
                }

                Button {
                    text: qsTr("Discard")
                    flat: true
                    onClicked: {
                        unsavedSceneDialog.close()
                        root.proceedToCodeEditor()
                    }
                }

                Button {
                    text: qsTr("Save & Open")
                    highlighted: true
                    onClicked: {
                        viewportItem.saveScene()
                        unsavedSceneDialog.close()
                        root.proceedToCodeEditor()
                    }
                }
            }
        }
    }

    // ── Dialog: Unsaved changes on Exit ─────────────────────────────────────
    Dialog {
        id: unsavedExitDialog
        anchors.centerIn: parent
        width: Math.min(parent.width - Theme.dp(48), Theme.dp(360))
        modal: true
        title: qsTr("Unsaved Changes")
        standardButtons: Dialog.NoButton

        Column {
            width: parent.width
            spacing: Theme.dp(Theme.spacingMd)

            Text {
                width: parent.width
                text: qsTr("You have unsaved changes in %1. Would you like to save before exiting?").arg(root.sceneName.length > 0 ? root.sceneName : qsTr("this scene"))
                font.pixelSize: Theme.dp(Theme.fontSm)
                color: Theme.textSecondary
                wrapMode: Text.WordWrap
            }

            Row {
                anchors.right: parent.right
                spacing: Theme.dp(Theme.spacingSm)

                Button {
                    text: qsTr("Cancel")
                    flat: true
                    onClicked: unsavedExitDialog.close()
                }

                Button {
                    text: qsTr("Discard")
                    flat: true
                    onClicked: {
                        unsavedExitDialog.close()
                        root.doExit()
                    }
                }

                Button {
                    text: qsTr("Save & Exit")
                    highlighted: true
                    onClicked: {
                        root.exitAfterSave = viewportItem.saveScene()
                    }
                }
            }
        }
    }

    // ── Place / Import Object Dialog ─────────────────────────────────────────
    PlaceObjectDialog {
        id: placeObjectDialog
        viewportItem: viewportItem
    }

    // ── Smooth loading screen for transitions & initial render ─────────────
    SceneLoadingOverlay {
        id: loadingOverlay
        anchors.fill: parent
        z: 95
        loading: root.viewportLoading || viewportItem.isSceneLoading
        errorText: root.loadFailure
        onCloseRequested: root.doExit()
        sceneName: root.sceneName
        statusText: !root.viewportSurfaceReady ? qsTr("Switching to landscape…")
            : viewportItem.isSceneLoading && viewportItem.loadingStatus.length > 0
                ? viewportItem.loadingStatus : root.loadingMessage
    }

    // ── Landscape gate — non-blocking so scenes always open freely ───────
    OrientationGate {
        anchors.fill: parent
        z: 100
        blocking: false
        visible: false
    }
}
