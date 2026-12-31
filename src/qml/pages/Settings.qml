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
            y: Theme.itemSpacingLarge
            width: parent.width
            spacing: Theme.itemSpacingLarge

            ListModel {
                id: viewModeModel
                ListElement { name: qsTr("Auto (by screen size)"); mode: "auto" }
                ListElement { name: qsTr("Mobile view"); mode: "mobile" }
                ListElement { name: qsTr("Desktop view"); mode: "desktop" }
            }

            GlacierRoller {
                id: viewModeRoller
                width: parent.width
                labelLeftMargin: Theme.itemSpacingLarge
                clip: true
                model: viewModeModel
                // Set when the roller is made: GlacierRoller 6.6.5 to 6.6.7 shows the next item when the index is
                // set after its items are created
                currentIndex: ["auto", "mobile", "desktop"].indexOf(browserSettings.userAgentMode)
                label: qsTr("Browser view")
                delegate: GlacierRollerItem {
                    Text {
                        height: viewModeRoller.itemHeight
                        verticalAlignment: Text.AlignVCenter
                        text: name
                        color: Theme.textColor
                        font.pixelSize: Theme.fontSizeMedium
                        font.bold: (viewModeRoller.activated && viewModeRoller.currentIndex === index)
                    }
                }
                onCurrentIndexChanged: {
                    if (viewModeModel.count > 0 && currentIndex >= 0 && currentIndex < viewModeModel.count) {
                        browserSettings.userAgentMode = viewModeModel.get(currentIndex).mode
                    }
                }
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

            CheckDelegate {
                width: parent.width
                text: qsTr("Open downloads automatically")
                checked: typeof browserSettings !== "undefined" && browserSettings.openAfterDownload
                onCheckedChanged: {
                    if (typeof browserSettings !== "undefined") browserSettings.openAfterDownload = checked
                }
            }

            CheckDelegate {
                width: parent.width
                text: qsTr("Ask where to save downloads")
                checked: typeof browserSettings !== "undefined" && browserSettings.askDownloadLocation
                onCheckedChanged: {
                    if (typeof browserSettings !== "undefined") browserSettings.askDownloadLocation = checked
                }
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

            ListViewItemWithActions {
                label: qsTr("Clear browsing data")
                description: qsTr("Choose what to clear")
                showNext: true
                iconVisible: false
                width: parent.width
                height: Theme.itemHeightLarge
                onClicked: pageStack.push(Qt.resolvedUrl("ClearDataPage.qml"))
            }
        }
    }
}
