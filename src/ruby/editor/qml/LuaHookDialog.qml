import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic as Controls

Rectangle {
    id: root
    required property var theme
    property string targetName: ""
    property var hooks: []
    property int selectedHook: -1
    property string errorText: ""
    property var drafts: ({})
    property alias scriptText: editor.text
    property alias scriptDocument: editor.textDocument
    signal submitted()
    signal cancelled()

    readonly property var currentHook: selectedHook >= 0 && selectedHook < hooks.length ? hooks[selectedHook] : null
    readonly property string currentSource: currentHook ? currentHook.source : ""
    readonly property string readOnlyReason: currentHook ? (currentHook.readOnlyReason || "") : ""
    readonly property color outline: theme.border
    readonly property color muted: theme.muted
    readonly property color foreground: theme.text
    readonly property color accent: theme.accent

    color: theme.surface
    radius: 8
    border.color: outline
    focus: true
    Keys.onEscapePressed: cancelled()
    onCurrentHookChanged: {
        editor.text = selectedHook in drafts ? drafts[selectedHook] : (currentHook ? currentHook.source : "")
        editor.cursorPosition = 0
        errorText = ""
    }

    component PickerButton: Controls.Button {
        id: control
        property bool primary: false
        padding: 9
        horizontalPadding: 14
        contentItem: Text {
            text: control.text
            font: control.font
            color: control.primary ? "white" : root.foreground
            opacity: control.enabled ? 1 : 0.5
            horizontalAlignment: Text.AlignHCenter
        }
        background: Rectangle {
            radius: 6
            color: control.primary ? (control.hovered ? root.theme.primaryHover : root.theme.primary)
                                   : (control.hovered ? root.theme.hover : root.theme.raised)
            border.color: control.activeFocus ? root.theme.focus : root.outline
            opacity: control.enabled ? 1 : 0.5
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: qsTr("Add Lua Script")
                font.pixelSize: 19
                font.bold: true
                color: root.foreground
            }
            Text {
                Layout.fillWidth: true
                text: root.targetName
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: root.muted
            }
        }
        Rectangle { Layout.fillWidth: true; height: 1; color: root.outline }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            ColumnLayout {
                Layout.preferredWidth: 205
                Layout.fillHeight: true
                Text {
                    text: qsTr("Add script via")
                    color: root.muted
                    font.bold: true
                }
                ListView {
                    id: hookList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 4
                    model: root.hooks
                    currentIndex: root.selectedHook
                    Controls.ScrollBar.vertical: Controls.ScrollBar {}
                    delegate: Controls.ItemDelegate {
                        id: link
                        required property var modelData
                        required property int index
                        width: hookList.width
                        padding: 8
                        highlighted: index === root.selectedHook
                        Accessible.name: modelData.label
                        background: Rectangle {
                            radius: 5
                            color: link.highlighted ? root.theme.selection : (link.hovered ? root.theme.hover : root.theme.raised)
                            border.color: link.activeFocus ? root.theme.focus : root.outline
                        }
                        contentItem: Column {
                            spacing: 3
                            Text {
                                width: parent.width
                                text: link.modelData.label
                                textFormat: Text.PlainText
                                color: root.foreground
                                wrapMode: Text.Wrap
                            }
                            Text { text: link.modelData.detail; color: root.muted; font.pixelSize: 11 }
                        }
                        onClicked: {
                            if (root.selectedHook >= 0)
                                root.drafts[root.selectedHook] = editor.text
                            root.selectedHook = index
                        }
                    }
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Text {
                    Layout.fillWidth: true
                    text: root.currentHook ? root.currentHook.label : ""
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: root.foreground
                    font.bold: true
                }
                Text {
                    Layout.fillWidth: true
                    visible: root.readOnlyReason.length > 0 || (root.currentHook && root.currentHook.bytecodeOnly)
                    text: root.readOnlyReason || qsTr("This hook has compiled bytecode only. Saving source replaces it.")
                    wrapMode: Text.Wrap
                    color: root.muted
                }
                Controls.ScrollView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    background: Rectangle { color: root.theme.canvas; radius: 6; border.color: root.outline }
                    Controls.TextArea {
                        id: editor
                        textFormat: TextEdit.PlainText
                        readOnly: root.readOnlyReason.length > 0
                        wrapMode: TextEdit.NoWrap
                        font.family: "monospace"
                        font.pixelSize: 13
                        padding: 10
                        color: root.foreground
                        selectionColor: root.theme.selection
                        selectedTextColor: root.theme.selectedText
                        placeholderText: qsTr("Write Lua for this hook…")
                        placeholderTextColor: root.muted
                        Accessible.name: qsTr("Lua source")
                        Keys.onPressed: event => {
                            if (event.key === Qt.Key_Tab && event.modifiers === Qt.NoModifier) {
                                insert(cursorPosition, "    ")
                                event.accepted = true
                            }
                            if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter) &&
                                (event.modifiers & Qt.ControlModifier) && apply.enabled) {
                                root.submitted()
                                event.accepted = true
                            }
                        }
                    }
                }
            }
        }
        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: root.errorText
            textFormat: Text.PlainText
            wrapMode: Text.WrapAnywhere
            color: root.theme.error
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            PickerButton { text: qsTr("Cancel"); onClicked: root.cancelled() }
            PickerButton {
                id: apply
                text: qsTr("Save Script")
                primary: true
                enabled: !!root.currentHook && !editor.readOnly && editor.text.trim().length > 0 && editor.text !== root.currentSource
                onClicked: root.submitted()
            }
        }
    }
}
