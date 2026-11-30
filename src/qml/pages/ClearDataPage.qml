import QtQuick
import Nemo
import Nemo.Controls
import Glacier.Controls.Settings 1.0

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

            RightCheckBox {
                id: historyCheck
                label: qsTr("Browsing history")
                checked: true
            }

            RightCheckBox {
                id: cookiesCheck
                label: qsTr("Cookies")
                checked: true
            }

            RightCheckBox {
                id: cacheCheck
                label: qsTr("Cache")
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
