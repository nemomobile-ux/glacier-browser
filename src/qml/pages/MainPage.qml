import QtQuick
import QtWebEngine
import Nemo
import Nemo.Controls

import "../components"

Page {
    id: mainPage

    property bool findVisible: false

    headerTools: HeaderToolsLayout {
        id: tools
        title: (tabRepeater.itemAt(tabModel.currentIndex) !== null) ? tabRepeater.itemAt(tabModel.currentIndex).title : qsTr("Browser")

        tools: [
            ToolButton {
                iconSource: "image://theme/clone"
                showCounter: true
                counterValue: tabModel.rowCount
                onClicked: {
                    pageStack.push(Qt.resolvedUrl("TabPage.qml"), {repeaterObject: tabRepeater})
                }
            },
            ToolButton {
                iconSource: "image://theme/bookmark"
                onClicked: {
                    pageStack.push(Qt.resolvedUrl("Bookmarks.qml"), {
                        bookmarksModel: bookmarksModel,
                        addUrl: addressLine.addressLineText,
                        addTitle: tools.title,
                        addIcon: (tabRepeater.itemAt(tabModel.currentIndex) !== null) ? tabRepeater.itemAt(tabModel.currentIndex).icon : ""
                    })
                }
            },
            ToolButton {
                iconSource: "image://theme/cog"
                onClicked: {
                    pageStack.push(Qt.resolvedUrl("Settings.qml"))
                }
            }
        ]
    }

    AddressLine{
        id: addressLine
        z: historySearch.z + 1
        anchors{
            top: parent.top
            left: parent.left
        }
    }

    Rectangle {
        id: findBar
        visible: mainPage.findVisible
        height: visible ? Theme.itemHeightExtraLarge : 0
        width: parent.width
        color: Theme.backgroundColor
        z: historySearch.z + 1
        anchors.top: addressLine.bottom

        Row {
            anchors.fill: parent
            anchors.margins: Theme.itemSpacingSmall
            spacing: Theme.itemSpacingSmall

            TextField {
                id: findField
                width: parent.width - closeFindButton.width - Theme.itemSpacingSmall * 3
                placeholderText: qsTr("Find on page")
                onTextChanged: {
                    var item = tabRepeater.itemAt(tabModel.currentIndex)
                    if (item) item.findInPage(text, false)
                }
            }

            Button {
                id: closeFindButton
                text: qsTr("Close")
                width: Theme.itemHeightExtraLarge * 1.5
                onClicked: {
                    mainPage.findVisible = false
                    findField.text = ""
                    var item = tabRepeater.itemAt(tabModel.currentIndex)
                    if (item) item.stopFind()
                }
            }
        }
    }

    Column {
        id: suggestionsColumn
        anchors.top: findBar.bottom
        z: 1000
        width: parent.width
        visible: historySearch.count > 0 || bookmarksSearch.count > 0

        Rectangle {
            anchors.fill: parent
            color: Theme.backgroundColor
            z: -1
        }

        ListView {
            id: historySearch
            model: historyModel
            width: parent.width
            height: Math.min(contentHeight, (parent.parent.height - addressLine.height - findBar.height) * 0.5)
            interactive: contentHeight > height
            visible: count > 0

            delegate: ListViewItemWithActions {
                label: title
                description: url
                showNext: true
                iconVisible: false
                width: (parent !== null) ? parent.width : 0
                height: Theme.itemHeightLarge

                onClicked: {
                    tabModel.addTab(url)
                    historyModel.searchClear()
                    bookmarksModel.filter = ""
                }

                actions: [
                    ActionButton {
                        iconSource: "image://theme/times"
                        onClicked: historyModel.removeFromHistory(url)
                    }
                ]
            }
        }

        ListView {
            id: bookmarksSearch
            model: bookmarksModel
            width: parent.width
            height: Math.min(contentHeight, (parent.parent.height - addressLine.height - findBar.height) * 0.3)
            interactive: contentHeight > height
            visible: count > 0 && bookmarksModel.filter.length > 0

            delegate: ListViewItemWithActions {
                label: title
                description: url
                showNext: true
                iconVisible: false
                width: (parent !== null) ? parent.width : 0
                height: Theme.itemHeightLarge

                onClicked: {
                    tabModel.addTab(url)
                    historyModel.searchClear()
                    bookmarksModel.filter = ""
                }
            }
        }
    }


    Repeater {
        id: tabRepeater
        width: parent.width
        height: parent.height - addressLine.height - findBar.height
        z: 1

        model: tabModel

        delegate: Loader {
            id: tabLoader
            width: tabRepeater.width
            height: tabRepeater.height
            anchors.top: findBar.bottom
            active: index === tabModel.currentIndex || hasBeenActive
            visible: index === tabModel.currentIndex

            property bool hasBeenActive: index === tabModel.currentIndex
            property string tabUrl: model.url
            property bool tabPrivate: model.isPrivate

            Connections {
                target: tabModel
                function onCurrentIndexChanged(idx) {
                    if (index === idx) tabLoader.hasBeenActive = true
                }
            }

            sourceComponent: WebContentView {
                id: webContent
                width: tabLoader.width
                height: tabLoader.height
                url: model.url
                tabIndex: index
                isPrivate: model.isPrivate
                webProfile: model.isPrivate && typeof privateProfile !== "undefined" ? privateProfile : WebEngineProfile.defaultProfile
                onFindRequested: {
                    mainPage.findVisible = true
                    findField.forceActiveFocus()
                }
                onBookmarkRequested: function(url, title, icon) {
                    pageStack.push(Qt.resolvedUrl("Bookmarks.qml"), {
                        bookmarksModel: bookmarksModel,
                        addUrl: url,
                        addTitle: title,
                        addIcon: icon
                    })
                }
            }
        }
    }

    Binding {
        target: addressLine; property: "addressLineText";
        value: {
            var ldr = tabRepeater.itemAt(tabModel.currentIndex)
            if (ldr && ldr.item) return ldr.item.url
            return (tabModel.currentIndex >= 0) ? tabModel.data(tabModel.index(tabModel.currentIndex, 0), 256) : ''
        }
    }

    Binding {
        target: addressLine
        property: "secure"
        value: addressLine.addressLineText.toString().toLowerCase().startsWith("https://")
    }




}
