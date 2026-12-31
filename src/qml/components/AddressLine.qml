import QtQuick
import Nemo
import Nemo.Controls

Item {
    id: addressLine
    width: parent.width

    property alias addressLineText: urlLine.text
    property alias inputActive: urlLine.activeFocus
    property bool secure: false
    property bool canGoBack: false

    signal securityInfoRequested()
    signal backRequested()

    height: urlLine.height + Theme.itemSpacingLarge * 2

    Image {
        id: backButton
        source: "image://theme/angle-left?" + Theme.textColor
        width: Theme.itemHeightExtraSmall
        height: Theme.itemHeightExtraSmall
        visible: addressLine.canGoBack
        anchors {
            left: parent.left
            leftMargin: Theme.itemSpacingLarge
            verticalCenter: parent.verticalCenter
        }

        MouseArea {
            anchors.fill: parent
            anchors.margins: -Theme.itemSpacingSmall
            onClicked: addressLine.backRequested()
        }
    }

    Image {
        id: lockIcon
        source: "image://theme/lock?" + Theme.textColor
        width: Theme.itemHeightExtraSmall
        height: Theme.itemHeightExtraSmall
        visible: addressLine.secure
        anchors {
            left: backButton.visible ? backButton.right : parent.left
            leftMargin: backButton.visible ? Theme.itemSpacingSmall : Theme.itemSpacingLarge
            verticalCenter: parent.verticalCenter
        }

        MouseArea {
            anchors.fill: parent
            anchors.margins: -Theme.itemSpacingSmall
            onClicked: addressLine.securityInfoRequested()
        }
    }

    TextField {
        id: urlLine
        anchors {
            left: lockIcon.visible ? lockIcon.right : (backButton.visible ? backButton.right : parent.left)
            right: parent.right
            verticalCenter: parent.verticalCenter
            leftMargin: (lockIcon.visible || backButton.visible) ? Theme.itemSpacingSmall : Theme.itemSpacingLarge
            rightMargin: Theme.itemSpacingLarge
        }
        inputMethodHints: Qt.ImhNoAutoUppercase
        placeholderText: qsTr("Search")

        onTextChanged: {
            // Only text typed by the user searches; the address of a shown page does not
            if (urlLine.activeFocus && !urlLine.text.startsWith("http")) {
                /*Need something another*/
                var cleanedString = urlLine.text.replace(/http?s?:?\/{0,2}/gm,'');

                if(cleanedString.length>2) {
                    historyModel.historySearch = cleanedString
                    if (typeof bookmarksModel !== "undefined") bookmarksModel.filter = cleanedString
                }
                else {
                    historyModel.historySearch = "";
                    if (typeof bookmarksModel !== "undefined") bookmarksModel.filter = ""
                }
            } else {
                historyModel.historySearch = "";
                if (typeof bookmarksModel !== "undefined") bookmarksModel.filter = ""
            }
        }

        onAccepted: {
            if (tabModel.currentIndex >= 0) {
                tabModel.changeTab(tabModel.currentIndex, urlLine.text)
            } else {
                tabModel.addTab(urlLine.text)
            }
            focus = false
            historyModel.searchClear()
            if (typeof bookmarksModel !== "undefined") bookmarksModel.filter = ""
        }
    }

    onAddressLineTextChanged: {
        if(!urlLine.focus) {
            urlLine.cursorPosition = 0
        }
    }

    Connections {
        target: tabModel
        function onTabChanged(idx, url) {
            if(idx === tabModel.currentIndex && !urlLine.activeFocus) {
                urlLine.text = url
            }
        }
    }
}
