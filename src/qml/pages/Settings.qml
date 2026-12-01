import QtQuick
import Nemo
import Nemo.Controls
import Glacier.Controls.Settings 1.0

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

            ListModel {
                id: viewModeModel
            }

            GlacierRoller {
                id: viewModeRoller
                width: parent.width
                clip: true
                model: viewModeModel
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

                Component.onCompleted: {
                    viewModeModel.append({ "name": qsTr("Auto (by screen size)"), "mode": "auto" })
                    viewModeModel.append({ "name": qsTr("Mobile view"), "mode": "mobile" })
                    viewModeModel.append({ "name": qsTr("Desktop view"), "mode": "desktop" })
                    for (var i = 0; i < viewModeModel.count; i++) {
                        if (viewModeModel.get(i).mode === browserSettings.userAgentMode) {
                            viewModeRoller.currentIndex = i
                            break
                        }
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

            RightCheckBox {
                label: qsTr("Open downloads automatically")
                checked: typeof browserSettings !== "undefined" && browserSettings.openAfterDownload
                onCheckedChanged: {
                    if (typeof browserSettings !== "undefined") browserSettings.openAfterDownload = checked
                }
            }

            RightCheckBox {
                label: qsTr("Ask where to save downloads")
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
