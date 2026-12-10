import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ".."
import "../components"

Item {
    id: root
    signal openFilesRequested()
    signal openFolderRequested(string folderPath)
    signal openPathRequested(string path)
    signal openToolsRequested(string toolName)
    signal openSettingsRequested()
    signal openDocsRequested(string documentId)
    signal newFileWizardRequested()

    readonly property var project: typeof rubyProject === "undefined" ? null : rubyProject
    readonly property var recents: typeof rubyFileModel === "undefined" ? [] : rubyFileModel.recentFiles
    property var projects: []
    property bool showAllProjects: false
    property bool showAllFiles: false

    function refreshProjects() { projects = project ? project.recentProjects() : [] }
    function handleBack() { return projectLoader.item && projectLoader.item.handleBack() }
    Component.onCompleted: refreshProjects()
    Connections {
        target: root.project
        function onActiveProjectChanged() { root.refreshProjects() }
    }
    Connections {
        target: typeof androidContext !== "undefined" ? androidContext : null
        function onFolderPicked(tag, path) {
            if (tag !== "home_workspace" || !path) return
            if (!(root.project && root.project.isProjectDirectory(path) && root.project.openProject(path)))
                root.openFolderRequested(path)
        }
    }
    NewProjectDialog { id: projectDialog }

    component SectionTitle: RowLayout {
        id: section
        property alias title: sectionLabel.text
        property string action: ""
        signal activated()
        Layout.fillWidth: true
        Layout.topMargin: Theme.dp(12)
        Label {
            id: sectionLabel
            Layout.fillWidth: true
            font.pixelSize: Theme.dp(19)
            font.weight: Font.DemiBold
            color: Theme.textPrimary
        }
        Button {
            id: sectionAction
            visible: section.action.length > 0
            text: section.action
            flat: true
            contentItem: Label {
                text: sectionAction.text
                color: Theme.textSecondary
                verticalAlignment: Text.AlignVCenter
            }
            onClicked: section.activated()
        }
    }

    component Tile: ItemDelegate {
        id: tile
        property string subtitle: ""
        property string glyph: ""
        property color tint: Theme.accentInk
        property bool primary: false
        Layout.fillWidth: true
        implicitHeight: Theme.dp(60)
        leftPadding: Theme.dp(10)
        rightPadding: Theme.dp(10)
        background: Rectangle {
            radius: Theme.dp(10)
            color: tile.down ? Theme.surface3 : tile.primary ? Theme.alpha(Theme.accentInk, .15) : Theme.surface1
            border.color: tile.primary ? Theme.alpha(Theme.accentInk, .6) : Theme.borderSubtle
        }
        contentItem: RowLayout {
            spacing: Theme.dp(8)
            Icon { visible: tile.glyph.length > 0; name: tile.glyph; size: Theme.dp(20); color: tile.tint }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: Theme.dp(2)
                Label {
                    Layout.fillWidth: true
                    text: tile.text
                    color: Theme.textPrimary
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                Label {
                    Layout.fillWidth: true
                    visible: tile.subtitle.length > 0
                    text: tile.subtitle
                    color: Theme.textSecondary
                    font.pixelSize: Theme.dp(11)
                    elide: Text.ElideMiddle
                }
            }
        }
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true
        ColumnLayout {
            width: Math.min(parent.width, Theme.dp(760))
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: Theme.dp(8)
            RowLayout {
                Layout.margins: Theme.dp(12)
                Layout.fillWidth: true
                Icon { name: "ruby"; size: Theme.dp(26); color: Theme.accentInk }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("Ruby Touch")
                    color: Theme.textPrimary
                    font.pixelSize: Theme.dp(23)
                    font.bold: true
                }
                IconButton { iconName: "gear"; buttonSize: Theme.dp(42); onClicked: root.openSettingsRequested() }
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.leftMargin: Theme.dp(12)
                Layout.rightMargin: Theme.dp(12)
                Layout.bottomMargin: Theme.dp(22)
                spacing: Theme.dp(8)
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: Theme.dp(116)
                    radius: Theme.dp(15)
                    border.color: Theme.alpha(Theme.accentInk, .35)
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0; color: Theme.surface1 }
                        GradientStop { position: 1; color: Theme.alpha(Theme.accentInk, .18) }
                    }
                    Image {
                        anchors.right: parent.right
                        anchors.rightMargin: Theme.dp(17)
                        anchors.verticalCenter: parent.verticalCenter
                        width: Theme.dp(88); height: width
                        source: "qrc:/svg/avatar_ruby_gem.svg"
                        fillMode: Image.PreserveAspectFit
                    }
                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left
                        anchors.leftMargin: Theme.dp(16)
                        width: parent.width - Theme.dp(130)
                        spacing: Theme.dp(5)
                        Label {
                            width: parent.width
                            text: root.project && root.project.hasActiveProject ? root.project.projectName : qsTr("Project workspace")
                            color: Theme.textPrimary
                            font.pixelSize: Theme.dp(22)
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }
                        Label {
                            width: parent.width
                            text: root.project && root.project.hasActiveProject ? root.project.projectRoot
                                  : qsTr("Open a project or browse assets to start editing.")
                            color: Theme.textSecondary
                            wrapMode: Text.Wrap
                            maximumLineCount: 2
                            elide: Text.ElideRight
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Tile { text: qsTr("New project"); glyph: "plus"; primary: true; onClicked: projectDialog.open() }
                    Tile {
                        text: qsTr("Open folder")
                        glyph: "folder"
                        onClicked: {
                            if (typeof androidContext !== "undefined" && androidContext)
                                androidContext.pickFolder("home_workspace")
                            else root.openFilesRequested()
                        }
                    }
                    Tile { text: qsTr("Assets"); glyph: "cube"; onClicked: root.openFilesRequested() }
                }
                Loader {
                    id: projectLoader
                    Layout.fillWidth: true
                    active: root.project && root.project.hasActiveProject
                    sourceComponent: ProjectWorkcenter {
                        onOpenFilesRequested: root.openFolderRequested(root.project.projectAssetsDir)
                    }
                }

                SectionTitle {
                    title: qsTr("Recent projects")
                    visible: root.projects.length > 0
                    action: root.projects.length > 2 ? (root.showAllProjects ? qsTr("Show less") : qsTr("View all")) : ""
                    onActivated: root.showAllProjects = !root.showAllProjects
                }
                Repeater {
                    model: root.showAllProjects ? root.projects : root.projects.slice(0, 2)
                    delegate: Tile {
                        required property var modelData
                        text: modelData.title
                        subtitle: modelData.path
                        glyph: "layers"
                        onClicked: root.openPathRequested(modelData.path)
                    }
                }
                SectionTitle {
                    title: qsTr("Recent files")
                    visible: root.recents.length > 0
                    action: root.recents.length > 3 ? (root.showAllFiles ? qsTr("Show less") : qsTr("View all")) : ""
                    onActivated: root.showAllFiles = !root.showAllFiles
                }
                Repeater {
                    model: root.showAllFiles ? root.recents : root.recents.slice(0, 3)
                    delegate: Tile {
                        required property var modelData
                        text: modelData.fileName
                        subtitle: modelData.filePath
                        glyph: /\.(glb|pod)$/i.test(text) ? "cube" : /\.scene$/i.test(text) ? "layers" : "file"
                        tint: glyph === "cube" ? Theme.colorModel : glyph === "layers" ? Theme.colorWarning : Theme.textSecondary
                        onClicked: root.openPathRequested(modelData.filePath)
                    }
                }

                SectionTitle { title: qsTr("Ruby Docs"); action: qsTr("Browse docs"); onActivated: root.openDocsRequested("") }
                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    Repeater {
                        model: [
                            { label: qsTr("Getting started"), doc: "RUBY_PROJECT_SPECIFICATION", glyph: "folder", details: qsTr("Projects and files") },
                            { label: qsTr("Scene editing"), doc: "scl_scenes", glyph: "layers", details: qsTr("Objects and components") },
                            { label: qsTr("Lua API"), doc: "lua_api_reference", glyph: "code", details: qsTr("Functions and events") },
                            { label: qsTr("Asset formats"), doc: "filerift_format_specification", glyph: "cube", details: qsTr("FileRift format guide") }
                        ]
                        delegate: Tile {
                            required property var modelData
                            text: modelData.label
                            subtitle: modelData.details
                            glyph: modelData.glyph
                            onClicked: root.openDocsRequested(modelData.doc)
                        }
                    }
                }
            }
        }
    }
}
