import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ".."

Rectangle {
    id: root
    anchors.fill: parent
    color: Theme.surface0
    visible: opacity > 0
    opacity: 0

    property string guideId: ""
    property string guideTitle: ""
    property string guideCategory: ""
    property string guideSvg: ""
    property string markdownContent: ""
    property int fontDelta: 0
    property int searchOffset: 0
    property string searchStatus: ""

    signal closed()

    Behavior on opacity { NumberAnimation { duration: Theme.durMed; easing.type: Easing.OutCubic } }

    function open(id, title, category, svg, qrcPath) {
        guideId = id
        guideTitle = title
        guideCategory = category
        guideSvg = svg
        fontDelta = 0
        search.text = ""
        if (typeof rubyToolsBridge !== "undefined" && rubyToolsBridge) {
            markdownContent = rubyToolsBridge.loadDocMarkdown(qrcPath ? qrcPath : id)
        } else if (typeof toolsBridge !== "undefined" && toolsBridge) {
            markdownContent = toolsBridge.loadDocMarkdown(qrcPath ? qrcPath : id)
        } else {
            markdownContent = "# " + title + "\n\nDocumentation loaded in offline preview."
        }
        flickable.contentY = 0
        opacity = 1
    }

    function findNext() {
        const query = search.text.toLowerCase()
        if (!query)
            return
        const content = mdViewer.getText(0, mdViewer.length).toLowerCase()
        var match = content.indexOf(query, searchOffset)
        if (match < 0 && searchOffset > 0)
            match = content.indexOf(query)
        if (match < 0) {
            searchStatus = qsTr("No match in this document")
            return
        }
        searchStatus = ""
        searchOffset = match + query.length
        mdViewer.select(match, searchOffset)
        const position = mdViewer.positionToRectangle(match)
        flickable.contentY = Math.max(0, Math.min(flickable.contentHeight - flickable.height,
            readerCol.y + mdViewer.y + position.y - Theme.dp(20)))
    }

    function close() {
        opacity = 0
        closed()
    }

    Column {
        anchors.fill: parent

        Rectangle {
            id: headerBar
            width: parent.width
            height: Theme.dp(62)
            color: Theme.surface1
            RowLayout {
                anchors.fill: parent
                anchors.margins: Theme.dp(8)
                spacing: Theme.dp(6)
                IconButton {
                    iconName: "arrow-left"
                    buttonSize: Theme.dp(44)
                    onClicked: root.close()
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Label {
                        Layout.fillWidth: true
                        text: root.guideTitle
                        color: Theme.textPrimary
                        font.weight: Font.DemiBold
                        font.pixelSize: Theme.dp(16)
                        elide: Text.ElideRight
                    }
                    Label {
                        Layout.fillWidth: true
                        text: root.guideCategory
                        color: Theme.textSecondary
                        font.pixelSize: Theme.dp(11)
                        elide: Text.ElideRight
                    }
                }
                Button { text: "A−"; flat: true; enabled: root.fontDelta > -3; onClicked: --root.fontDelta }
                Button { text: "A+"; flat: true; enabled: root.fontDelta < 5; onClicked: ++root.fontDelta }
            }
        }

        Rectangle {
            id: searchBar
            width: parent.width
            height: Theme.dp(55)
            color: Theme.surface1
            TextField {
                id: search
                anchors.left: parent.left
                anchors.leftMargin: Theme.dp(12)
                anchors.right: nextMatch.left
                anchors.verticalCenter: parent.verticalCenter
                placeholderText: qsTr("Find in document")
                onTextChanged: {
                    root.searchOffset = 0
                    root.searchStatus = ""
                    mdViewer.deselect()
                }
                onAccepted: root.findNext()
            }
            Button {
                id: nextMatch
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Find next")
                enabled: search.text.length > 0
                onClicked: root.findNext()
            }
        }
        Label {
            id: searchFeedback
            visible: root.searchStatus.length > 0
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: root.searchStatus
            color: Theme.textSecondary
        }

        // ── Scrollable Markdown Reader Content ──────────────────────────
        Flickable {
            id: flickable
            width: parent.width
            height: parent.height - headerBar.height - searchBar.height -
                    (searchFeedback.visible ? searchFeedback.height : 0)
            contentHeight: readerCol.implicitHeight + Theme.dp(Theme.spacingXl) * 2
            clip: true
            ScrollBar.vertical: ScrollBar {}
            boundsBehavior: Flickable.StopAtBounds

            Column {
                id: readerCol
                x: Theme.dp(Theme.paddingScreen)
                width: parent.width - Theme.dp(Theme.paddingScreen) * 2
                topPadding: Theme.dp(Theme.spacingLg)
                spacing: Theme.dp(Theme.spacingLg)

                // Styled Markdown Viewer
                TextEdit {
                    id: mdViewer
                    width: parent.width
                    readOnly: true
                    selectByMouse: true
                    persistentSelection: true
                    textFormat: TextEdit.MarkdownText
                    wrapMode: TextEdit.Wrap
                    color: Theme.textPrimary
                    font.pixelSize: Theme.dp(Theme.fontMd + root.fontDelta)
                    font.family: Theme.fontFamily
                    text: root.markdownContent

                    // Custom styling for links
                    onLinkActivated: (link) => {
                        Qt.openUrlExternally(link)
                    }
                }

            }
        }
    }
}
