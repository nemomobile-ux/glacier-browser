import QtQuick
import Nemo
import Nemo.Controls

Page {
    id: settingsPage

    headerTools: HeaderToolsLayout {
        title: qsTr("Settings")
        showBackButton: true
    }

    Flickable {
        anchors.fill: parent
        contentHeight: contentColumn.height + Theme.itemSpacingLarge * 2
        clip: true

        Column {
            id: contentColumn
            width: parent.width
            spacing: Theme.itemSpacingLarge

            Label {
                text: qsTr("Browser view")
                font.pixelSize: Theme.fontSizeLarge
                anchors {
                    left: parent.left
                    leftMargin: Theme.itemSpacingLarge
                    right: parent.right
                    rightMargin: Theme.itemSpacingLarge
                    topMargin: Theme.itemSpacingLarge
                }
            }

            ListViewItemWithActions {
                label: qsTr("Auto (by screen size)")
                showNext: false
                iconVisible: false
                selected: browserSettings.userAgentMode === "auto"
                width: parent.width
                height: Theme.itemHeightLarge
                onClicked: browserSettings.userAgentMode = "auto"
            }

            ListViewItemWithActions {
                label: qsTr("Mobile view")
                showNext: false
                iconVisible: false
                selected: browserSettings.userAgentMode === "mobile"
                width: parent.width
                height: Theme.itemHeightLarge
                onClicked: browserSettings.userAgentMode = "mobile"
            }

            ListViewItemWithActions {
                label: qsTr("Desktop view")
                showNext: false
                iconVisible: false
                selected: browserSettings.userAgentMode === "desktop"
                width: parent.width
                height: Theme.itemHeightLarge
                onClicked: browserSettings.userAgentMode = "desktop"
            }

            ListViewItemWithActions {
                label: qsTr("Search engines")
                description: qsTr("Manage default and custom search plugins")
                showNext: true
                iconVisible: false
                width: parent.width
                height: Theme.itemHeightLarge
                onClicked: pageStack.push(Qt.resolvedUrl("SearchEngines.qml"))
            }

            ListViewItemWithActions {
                label: qsTr("History")
                description: qsTr("View and clear browsing history")
                showNext: true
                iconVisible: false
                width: parent.width
                height: Theme.itemHeightLarge
                onClicked: pageStack.push(Qt.resolvedUrl("HistoryPage.qml"))
            }

            ListViewItemWithActions {
                label: qsTr("Downloads")
                description: qsTr("View downloaded files")
                showNext: true
                iconVisible: false
                width: parent.width
                height: Theme.itemHeightLarge
                onClicked: pageStack.push(Qt.resolvedUrl("DownloadsPage.qml"))
            }

            Label {
                text: qsTr("Privacy")
                font.pixelSize: Theme.fontSizeLarge
                anchors {
                    left: parent.left
                    leftMargin: Theme.itemSpacingLarge
                    right: parent.right
                    rightMargin: Theme.itemSpacingLarge
                }
            }

            ListViewItemWithActions {
                label: qsTr("Clear history")
                showNext: false
                iconVisible: false
                width: parent.width
                height: Theme.itemHeightLarge
                onClicked: historyModel.clearHistory()
            }

            ListViewItemWithActions {
                label: qsTr("Clear cookies")
                showNext: false
                iconVisible: false
                width: parent.width
                height: Theme.itemHeightLarge
                onClicked: browserSettings.clearCookies()
            }

            ListViewItemWithActions {
                label: qsTr("Clear cache")
                showNext: false
                iconVisible: false
                width: parent.width
                height: Theme.itemHeightLarge
                onClicked: browserSettings.clearCache()
            }

            ListViewItemWithActions {
                label: qsTr("Clear all browsing data")
                showNext: false
                iconVisible: false
                width: parent.width
                height: Theme.itemHeightLarge
                onClicked: {
                    historyModel.clearHistory()
                    browserSettings.clearBrowsingData()
                }
            }
        }
    }
}
