import QtQuick
import Nemo
import Nemo.Controls

Page {

    property var repeaterObject: null

    headerTools: HeaderToolsLayout {
        id: tools
        title: qsTr("Tabs")
        showBackButton: tabModel.rowCount === 0; // user should always choose the page he want to go
//        tools: [
//            ToolButton {
//                iconSource: "image://theme/plus"
//                onClicked: {
//                    console.log("add empty tab")
//                    tabModel.addTab("https://nemomobile.net");
//                    if (stackView) {
//                        stackView.pop()
//                    }

//                }
//            }
//        ]
    }


    ListView {
        id: tabsView
        model: tabModel
        clip: true
        section.property: ""
        section.delegate: Item { width: 0; height: 0 }
        Component.onCompleted: section.property = ""

        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
            bottom: newTabButtons.top
            bottomMargin: Theme.itemSpacingLarge
        }

        delegate: ListViewItemWithActions {
            label: ((repeaterObject !== null) && (repeaterObject.itemAt(index) !== null) && repeaterObject.itemAt(index).title.length > 0)
                   ? ((model.isPrivate ? qsTr("Private: ") : "") + repeaterObject.itemAt(index).title)
                   : ((model.isPrivate ? qsTr("Private: ") : "") + url)
            showNext: false
            icon: ((repeaterObject !== null) && (repeaterObject.itemAt(index) !== null)) ? repeaterObject.itemAt(index).icon : ""
            iconVisible: true
            iconColorized: false
            width: (parent != null) ? parent.width : 0
            height: Theme.itemHeightLarge

            onClicked: {
                tabModel.currentIndex = index
                if (stackView) {
                    stackView.pop()
                }
            }

            actions: [
                ActionButton {
                    iconSource: "image://theme/times"
                    onClicked: {
                        tabModel.removeTab(index)
                    }
                }
            ]
        }
    }

    Column {
        id: newTabButtons
        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
            margins: Theme.itemSpacingLarge
        }
        spacing: Theme.itemSpacingSmall

        Row {
            width: parent.width
            spacing: Theme.itemSpacingLarge

            Button {
                width: (parent.width - Theme.itemSpacingLarge) / 2
                text: qsTr("Reopen closed tab")
                enabled: tabModel.canReopenTab
                onClicked: {
                    tabModel.reopenLastTab()
                    if (stackView) stackView.pop()
                }
            }

            Button {
                width: (parent.width - Theme.itemSpacingLarge) / 2
                text: qsTr("Close all tabs")
                onClicked: tabModel.closeAllTabs()
            }
        }

        Row {
            width: parent.width
            spacing: Theme.itemSpacingLarge

            Button {
                width: (parent.width - Theme.itemSpacingLarge) / 2
                text: qsTr("New tab")
                onClicked: {
                    var homeUrl = (typeof searchEngineModel !== "undefined" && searchEngineModel.defaultHomeUrl)
                            ? searchEngineModel.defaultHomeUrl()
                            : "https://duckduckgo.com"
                    tabModel.addTab(homeUrl, false)
                    if (stackView) {
                        stackView.pop()
                    }
                }
            }

            Button {
                width: (parent.width - Theme.itemSpacingLarge) / 2
                text: qsTr("New private tab")
                onClicked: {
                    var homeUrl = (typeof searchEngineModel !== "undefined" && searchEngineModel.defaultHomeUrl)
                            ? searchEngineModel.defaultHomeUrl()
                            : "https://duckduckgo.com"
                    tabModel.addTab(homeUrl, true)
                    if (stackView) {
                        stackView.pop()
                    }
                }
            }
        }
    }

    Connections {
        target: tabModel
        function onRowCountChanged() {
            if (tabModel.rowCount === 0 && stackView) {
                stackView.pop()
            }
        }
    }

}
