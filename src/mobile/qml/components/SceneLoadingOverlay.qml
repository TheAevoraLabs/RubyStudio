import QtQuick
import ".."

Rectangle {
    id: root
    property bool loading: false
    property string sceneName: ""
    property string statusText: qsTr("Opening scene…")

    color: Theme.surface0
    visible: loading

    MouseArea { anchors.fill: parent }

    Column {
        anchors.centerIn: parent
        width: Math.min(parent.width - Theme.dp(36), Theme.dp(320))
        spacing: Theme.dp(6)

        Text {
            width: parent.width
            text: root.sceneName
            color: Theme.textPrimary
            font.pixelSize: Theme.dp(16)
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideMiddle
            visible: text.length > 0
        }

        Text {
            width: parent.width
            text: root.statusText
            color: Theme.textSecondary
            font.pixelSize: Theme.dp(12)
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
        }
    }
}
