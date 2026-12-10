import QtQuick
import QtQuick.Controls
import ".."

Rectangle {
    id: root
    property bool loading: false
    property string sceneName: ""
    property string statusText: qsTr("Opening scene…")
    property string errorText: ""
    signal closeRequested()

    color: Theme.surface0
    visible: loading || errorText.length > 0

    MouseArea { anchors.fill: parent }

    Column {
        anchors.centerIn: parent
        width: Math.min(parent.width - Theme.dp(40), Theme.dp(360))
        spacing: Theme.dp(12)

        Text {
            width: parent.width
            text: root.sceneName
            color: Theme.textPrimary
            font.pixelSize: Theme.dp(18)
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideMiddle
        }

        ProgressBar {
            width: parent.width
            indeterminate: true
            visible: root.loading && root.errorText.length === 0
        }

        Text {
            width: parent.width
            text: root.errorText || root.statusText
            color: Theme.textSecondary
            font.pixelSize: Theme.dp(13)
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }

        Button {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: root.errorText.length > 0
            text: qsTr("Back to files")
            onClicked: root.closeRequested()
        }
    }
}
