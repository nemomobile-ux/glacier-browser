import QtQuick
import Nemo
import Nemo.Controls

Page {
    id: clearDataPage

    headerTools: HeaderToolsLayout {
        title: qsTr("Clear browsing data")
        showBackButton: true
    }

    Flickable {
        anchors.fill: parent
        contentHeight: contentColumn.height + Theme.itemSpacingLarge * 2
        clip: true

        Column {
            id: contentColumn
            width: parent.width
            spacing: Theme.itemSpacingSmall

            CheckDelegate {
                id: historyCheck
                width: parent.width
                text: qsTr("Browsing history")
                checked: true
            }

            CheckDelegate {
                id: cookiesCheck
                width: parent.width
                text: qsTr("Cookies")
                checked: true
            }

            CheckDelegate {
                id: cacheCheck
                width: parent.width
                text: qsTr("Cache")
                checked: true
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Clear selected")
                enabled: historyCheck.checked || cookiesCheck.checked || cacheCheck.checked
                onClicked: {
                    if (historyCheck.checked) historyModel.clearHistory()
                    if (cookiesCheck.checked) browserSettings.clearCookies()
                    if (cacheCheck.checked) browserSettings.clearCache()
                    pageStack.pop()
                }
            }
        }
    }
}
