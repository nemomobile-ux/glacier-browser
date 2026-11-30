import QtQuick
import Nemo
import Nemo.Controls

Item {
    id: addressLine
    width: parent.width

    property alias addressLineText: urlLine.text

    height: urlLine.height + Theme.itemSpacingLarge * 2

    TextField {
        id: urlLine
        anchors {
            left: parent.left
            right: parent.right
            verticalCenter: parent.verticalCenter
            leftMargin: Theme.itemSpacingLarge
            rightMargin: Theme.itemSpacingLarge
        }
        inputMethodHints: Qt.ImhNoAutoUppercase
        placeholderText: qsTr("Search")

        onTextChanged: {
            if(urlLine.length>0) {
                urlLine.forceActiveFocus()
            }

            if(!urlLine.text.startsWith("http")) {
                /*Need something another*/
                var cleanedString = urlLine.text.replace(/http?s?:?\/{0,2}/gm,'');

                if(cleanedString.length>2) {
                    console.log("Search in history: " + cleanedString)
                    historyModel.historySearch = cleanedString
                }
                else {
                    historyModel.historySearch = "";
                }
            } else {
                historyModel.historySearch = "";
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
            if(idx === tabModel.currentIndex) {
                urlLine.text = url
            }
        }
    }
}
