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

    Row {
        id: periodFilterRow
        anchors {
            top: historySearchField.bottom
            left: parent.left
            right: parent.right
            margins: Theme.itemSpacingLarge
        }
        spacing: Theme.itemSpacingSmall

        property var periods: [
            { label: qsTr("All"), value: "all" },
            { label: qsTr("Today"), value: "today" },
            { label: qsTr("7 days"), value: "week" },
            { label: qsTr("30 days"), value: "month" }
        ]

        Repeater {
            model: periodFilterRow.periods
            delegate: Rectangle {
                radius: Theme.dp(4)
                color: historyModel.periodFilter === modelData.value ? Theme.accentColor : "transparent"
                border.color: Theme.accentColor
                border.width: 1
                height: Theme.itemHeightExtraSmall
                width: (periodFilterRow.width - Theme.itemSpacingSmall * 3) / 4

                Label {
                    anchors.centerIn: parent
                    text: modelData.label
                    font.pixelSize: Theme.fontSizeSmall
                    color: historyModel.periodFilter === modelData.value ? Theme.backgroundColor : Theme.textColor
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: historyModel.periodFilter = modelData.value
                }
            }
        }
    }

    ListView {
        id: historyView
        anchors {
            top: periodFilterRow.bottom
            left: parent.left
            right: parent.right
            bottom: parent.bottom
            topMargin: Theme.itemSpacingSmall
        }
        clip: true
        model: historyModel
        section.property: "section"
        section.criteria: ViewSection.FullString
        section.delegate: Rectangle {
            width: (parent != null) ? parent.width : 0
            height: Theme.itemHeightExtraSmall
            color: "transparent"
            Label {
                anchors {
                    left: parent.left
                    leftMargin: Theme.itemSpacingLarge
                    verticalCenter: parent.verticalCenter
                }
                text: {
                    if (section === "Today") return qsTr("Today")
                    if (section === "Yesterday") return qsTr("Yesterday")
                    if (section === "Last 7 days") return qsTr("Last 7 days")
                    if (section === "Last 30 days") return qsTr("Last 30 days")
                    if (section === "Older") return qsTr("Older")
                    return qsTr("Unknown")
                }
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.accentColor
            }
        }

        delegate: ListViewItemWithActions {
            label: title
            description: url
            showNext: false
            iconVisible: false
            width: (parent != null) ? parent.width : 0
            height: Theme.itemHeightLarge

            onClicked: {
                // The new tab clears the history search, which destroys this delegate: leave the page first
                var pageUrl = url
                pageStack.pop(null)
                tabModel.addTab(pageUrl)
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
