import QtQuick
import Nemo
import Nemo.Controls

Page {
    id: tabPage

    property var repeaterObject: null

    headerTools: HeaderToolsLayout {
        id: tools
        title: qsTr("Tabs")
        showBackButton: tabModel.rowCount === 0
    }

    GridView {
        id: tabsGrid
        model: tabModel
        clip: true
        cellWidth: width > Theme.itemWidthExtraLarge * 4 ? width / 3 : width / 2
        cellHeight: Theme.itemHeightExtraLarge * 3

        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
            bottom: newTabButtons.top
            margins: Theme.itemSpacingSmall
            bottomMargin: Theme.itemSpacingLarge
        }

        delegate: Item {
            id: delegateRoot
            width: tabsGrid.cellWidth
            height: tabsGrid.cellHeight

            property bool held: false

            Rectangle {
                id: tileRect
                anchors.fill: parent
                anchors.margins: Theme.itemSpacingSmall
                radius: Theme.dp(4)
                // A dark tile: its labels use the text color of the theme
                color: Theme.fillDarkColor
                border.color: index === tabModel.currentIndex ? Theme.accentColor : "transparent"
                border.width: Theme.dp(2)
                opacity: dragArea.drag.active ? 0.7 : 1.0
                scale: dragArea.drag.active ? 1.03 : 1.0

                Rectangle {
                    id: previewArea
                    anchors {
                        left: parent.left
                        right: parent.right
                        top: parent.top
                        margins: Theme.itemSpacingSmall
                    }
                    height: parent.height - infoArea.height - Theme.itemSpacingSmall * 3
                    color: Theme.backgroundColor
                    radius: Theme.dp(2)
                    clip: true

                    Image {
                        anchors.fill: parent
                        anchors.margins: Theme.itemSpacingSmall
                        source: (model.thumbPath && model.thumbPath.length > 0) ? model.thumbPath : ""
                        fillMode: Image.PreserveAspectCrop
                        visible: model.thumbPath && model.thumbPath.length > 0
                    }

                    Image {
                        anchors.centerIn: parent
                        width: Theme.itemHeightExtraLarge
                        height: Theme.itemHeightExtraLarge
                        source: {
                            if (model.icon && model.icon.length > 0) return model.icon
                            if (repeaterObject !== null && repeaterObject.itemAt(index) !== null) {
                                var it = repeaterObject.itemAt(index)
                                var view = it.item ? it.item : it
                                return view.icon ? view.icon : ""
                            }
                            return ""
                        }
                        fillMode: Image.PreserveAspectFit
                        opacity: 0.5
                        visible: !(model.thumbPath && model.thumbPath.length > 0)
                    }

                    Label {
                        anchors.centerIn: parent
                        visible: model.isPrivate
                        text: qsTr("Private")
                        font.pixelSize: Theme.fontSizeSmall
                    }
                }

                Column {
                    id: infoArea
                    anchors {
                        left: parent.left
                        right: parent.right
                        bottom: parent.bottom
                        margins: Theme.itemSpacingSmall
                    }
                    spacing: Theme.itemSpacingSmall / 2

                    Label {
                        width: parent.width
                        elide: Text.ElideRight
                        font.pixelSize: Theme.fontSizeSmall
                        text: {
                            if (model.title && model.title.length > 0) return model.title
                            if (repeaterObject !== null && repeaterObject.itemAt(index) !== null) {
                                var it = repeaterObject.itemAt(index)
                                var view = it.item ? it.item : it
                                return (view.title && view.title.length > 0) ? view.title : url
                            }
                            return url
                        }
                    }

                    Label {
                        width: parent.width
                        elide: Text.ElideMiddle
                        font.pixelSize: Theme.fontSizeTiny
                        opacity: 0.7
                        text: url
                    }
                }

                MouseArea {
                    id: dragArea
                    anchors.fill: parent
                    pressAndHoldInterval: 400
                    drag.target: held ? tileRect : undefined
                    drag.axis: Drag.XAndYAxis

                    onClicked: {
                        if (!delegateRoot.held) {
                            tabModel.currentIndex = index
                            if (stackView) stackView.pop()
                        }
                    }

                    onPressAndHold: {
                        delegateRoot.held = true
                        tileRect.z = 100
                    }

                    onReleased: {
                        if (delegateRoot.held) {
                            delegateRoot.held = false
                            tileRect.z = 0
                            tileRect.x = 0
                            tileRect.y = 0
                            var center = delegateRoot.mapToItem(tabsGrid.contentItem, delegateRoot.width / 2, delegateRoot.height / 2)
                            var targetIndex = tabsGrid.indexAt(center.x, center.y)
                            if (targetIndex >= 0 && targetIndex !== index) {
                                tabModel.moveTab(index, targetIndex)
                            }
                        }
                    }
                }

                // The icons have the text color of the theme on a round background of the theme color, so that they
                // show over any page, in a dark and a light theme
                Rectangle {
                    id: menuButton
                    anchors {
                        top: parent.top
                        left: parent.left
                        margins: Theme.itemSpacingSmall
                    }
                    width: Theme.itemHeightMedium
                    height: Theme.itemHeightMedium
                    radius: width / 2
                    color: Qt.alpha(Theme.backgroundColor, 0.7)
                    z: 2
                    Image {
                        anchors.centerIn: parent
                        width: Theme.itemHeightExtraSmall
                        height: Theme.itemHeightExtraSmall
                        source: "image://theme/bars?" + Theme.textColor
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: tabActionMenu.open(index)
                    }
                }

                Rectangle {
                    id: closeButton
                    anchors {
                        top: parent.top
                        right: parent.right
                        margins: Theme.itemSpacingSmall
                    }
                    width: Theme.itemHeightMedium
                    height: Theme.itemHeightMedium
                    radius: width / 2
                    color: menuButton.color
                    z: 2
                    Image {
                        anchors.centerIn: parent
                        width: Theme.itemHeightExtraSmall
                        height: Theme.itemHeightExtraSmall
                        source: "image://theme/times?" + Theme.textColor
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: tabModel.removeTab(index)
                    }
                }
            }
        }
    }

    Rectangle {
        id: tabActionMenu
        property int tabIndex: -1
        function open(idx) { tabIndex = idx; visible = true }
        anchors.fill: parent
        visible: false
        color: "#80000000"
        z: 10
        MouseArea { anchors.fill: parent; onClicked: tabActionMenu.visible = false }
        Rectangle {
            width: parent.width - Theme.itemSpacingLarge * 2
            height: menuCol.height + Theme.itemSpacingLarge * 2
            anchors.centerIn: parent
            color: Theme.backgroundColor
            radius: Theme.dp(4)
            Column {
                id: menuCol
                width: parent.width - Theme.itemSpacingLarge * 2
                anchors.centerIn: parent
                spacing: Theme.itemSpacingLarge
                Label {
                    width: parent.width; text: qsTr("Close tab")
                    MouseArea { anchors.fill: parent; onClicked: { tabModel.removeTab(tabActionMenu.tabIndex); tabActionMenu.visible = false } }
                }
                Label {
                    width: parent.width; text: qsTr("Close other tabs")
                    MouseArea { anchors.fill: parent; onClicked: { tabModel.closeOtherTabs(tabActionMenu.tabIndex); tabActionMenu.visible = false } }
                }
                Label {
                    width: parent.width; text: qsTr("Close tabs to left")
                    MouseArea { anchors.fill: parent; onClicked: { tabModel.closeTabsToLeft(tabActionMenu.tabIndex); tabActionMenu.visible = false } }
                }
                Label {
                    width: parent.width; text: qsTr("Close tabs to right")
                    MouseArea { anchors.fill: parent; onClicked: { tabModel.closeTabsToRight(tabActionMenu.tabIndex); tabActionMenu.visible = false } }
                }
                Label {
                    width: parent.width; text: qsTr("Duplicate tab")
                    MouseArea { anchors.fill: parent; onClicked: { tabModel.duplicateTab(tabActionMenu.tabIndex); tabActionMenu.visible = false } }
                }
                Label {
                    width: parent.width; text: qsTr("Move left")
                    visible: tabActionMenu.tabIndex > 0
                    MouseArea { anchors.fill: parent; onClicked: { tabModel.moveTab(tabActionMenu.tabIndex, tabActionMenu.tabIndex - 1); tabActionMenu.tabIndex = tabActionMenu.tabIndex - 1 } }
                }
                Label {
                    width: parent.width; text: qsTr("Move right")
                    visible: tabActionMenu.tabIndex >= 0 && tabActionMenu.tabIndex < tabModel.rowCount - 1
                    MouseArea { anchors.fill: parent; onClicked: { tabModel.moveTab(tabActionMenu.tabIndex, tabActionMenu.tabIndex + 1); tabActionMenu.tabIndex = tabActionMenu.tabIndex + 1 } }
                }
            }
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
                            ? searchEngineModel.defaultHomeUrl
                            : "https://duckduckgo.com"
                    tabModel.addTab(homeUrl, false)
                    if (stackView) stackView.pop()
                }
            }

            Button {
                width: (parent.width - Theme.itemSpacingLarge) / 2
                text: qsTr("New private tab")
                onClicked: {
                    var homeUrl = (typeof searchEngineModel !== "undefined" && searchEngineModel.defaultHomeUrl)
                            ? searchEngineModel.defaultHomeUrl
                            : "https://duckduckgo.com"
                    tabModel.addTab(homeUrl, true)
                    if (stackView) stackView.pop()
                }
            }
        }
    }

    Connections {
        target: tabModel
        function onRowCountChanged() {
            if (tabModel.rowCount === 0 && stackView) stackView.pop()
        }
    }
}
