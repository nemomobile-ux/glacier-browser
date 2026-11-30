import QtQuick
import Nemo
import Nemo.Controls

Page {
    id: historyPage

    headerTools: HeaderToolsLayout {
        title: qsTr("History")
        showBackButton: true
        tools: [
            ToolButton {
                iconSource: "image://theme/trash"
                onClicked: historyModel.clearHistory()
            }
        ]
    }

    Component.onCompleted: historyModel.reload()

    TextField {
        id: historySearchField
        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
            margins: Theme.itemSpacingLarge
        }
        placeholderText: qsTr("Search history")
        onTextChanged: historyModel.historySearch = text
    }

    ListView {
        id: historyView
        anchors {
            top: historySearchField.bottom
            left: parent.left
            right: parent.right
            bottom: parent.bottom
            topMargin: Theme.itemSpacingSmall
        }
        clip: true
        model: historyModel

        delegate: ListViewItemWithActions {
            label: title
            description: url
            showNext: false
            iconVisible: false
            width: (parent != null) ? parent.width : 0
            height: Theme.itemHeightLarge

            onClicked: {
                tabModel.addTab(url)
                if (pageStack) {
                    pageStack.pop()
                }
            }

            actions: [
                ActionButton {
                    iconSource: "image://theme/times"
                    onClicked: historyModel.removeFromHistory(url)
                }
            ]
        }

        Label {
            anchors.centerIn: parent
            visible: historyView.count === 0
            text: qsTr("No history")
            font.pixelSize: Theme.fontSizeLarge
            color: Theme.textColor
        }
    }
}
