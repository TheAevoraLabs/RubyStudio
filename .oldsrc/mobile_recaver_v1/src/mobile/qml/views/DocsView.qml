import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ".."
import "../components"

Page {
    id: root
    property string initialDocument: ""
    signal backRequested()
    readonly property var documents: typeof rubyToolsBridge !== "undefined"
                                     ? rubyToolsBridge.getModdingGuides() : []
    property int section: 0
    readonly property var results: {
        const query = filter.text.trim().toLowerCase()
        return documents.filter(doc => {
            const reference = doc.qrcPath.startsWith(":/catalog/") ||
                doc.id === "enums_and_constants" || doc.id === "RUBY_PROJECT_SPECIFICATION"
            const matchesSection = section === 0 || (section === 1 ? !reference : reference)
            return matchesSection && (!query ||
                [doc.title, doc.category, doc.tag, doc.desc].join(" ").toLowerCase().includes(query))
        })
    }

    function openDocument(doc) {
        if (doc)
            reader.open(doc.id, doc.title, doc.category, "", doc.qrcPath)
    }
    function handleBack() {
        if (!reader.visible)
            return false
        reader.close()
        return true
    }

    Component.onCompleted: openDocument(documents.find(doc => doc.id === initialDocument))

    background: Rectangle { color: Theme.surface0 }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.dp(16)
        spacing: Theme.dp(10)

        RowLayout {
            IconButton {
                iconName: "arrow-left"
                buttonSize: Theme.dp(44)
                onClicked: root.backRequested()
            }
            Label {
                text: qsTr("Ruby Docs")
                font.pixelSize: Theme.dp(20)
                font.bold: true
                color: Theme.textPrimary
            }
        }

        TextField {
            id: filter
            Layout.fillWidth: true
            placeholderText: qsTr("Filter guides and references")
        }

        RowLayout {
            Layout.fillWidth: true
            Repeater {
                model: [qsTr("All"), qsTr("Guides"), qsTr("API & reference")]
                delegate: Button {
                    required property int index
                    required property string modelData
                    Layout.fillWidth: true
                    text: modelData
                    highlighted: root.section === index
                    flat: !highlighted
                    onClicked: root.section = index
                }
            }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: Theme.dp(6)
            model: root.results
            ScrollBar.vertical: ScrollBar { }
            delegate: ItemDelegate {
                required property var modelData
                width: ListView.view.width
                implicitHeight: Theme.dp(76)
                onClicked: root.openDocument(modelData)
                background: Rectangle {
                    radius: Theme.dp(6)
                    color: parent.down ? Theme.surface2 : Theme.surface1
                    border.color: Theme.borderSubtle
                }
                contentItem: ColumnLayout {
                    spacing: Theme.dp(3)
                    Label {
                        text: modelData.category
                        color: Theme.accentInk
                        font.pixelSize: Theme.dp(10)
                    }
                    Label {
                        Layout.fillWidth: true
                        text: modelData.title
                        color: Theme.textPrimary
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    Label {
                        Layout.fillWidth: true
                        text: modelData.desc
                        color: Theme.textSecondary
                        elide: Text.ElideRight
                    }
                }
            }
            Label {
                anchors.centerIn: parent
                visible: root.results.length === 0
                text: qsTr("No matching documents")
                color: Theme.textSecondary
            }
        }
    }

    GuideReaderView { id: reader }
}
