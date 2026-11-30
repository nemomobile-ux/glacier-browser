import QtQuick
import Nemo
import Nemo.Controls

Page {

    property string addUrl: ""
    property string addTitle: ""
    property string addIcon: ""
    property var bookmarksModel: null
    property string editOldUrl: ""

    headerTools: HeaderToolsLayout {
        id: tools
        title: qsTr("Bookmarks")
        showBackButton: true
        tools: [
            ToolButton {
                iconSource: "image://theme/plus"
                onClicked: {
                    console.log("add bookmark: " + addUrl + " " + bookmarksModel + " " + addIcon)
                    bookmarksModel.insertToBookmarks(addUrl, addTitle, addIcon)
                }
            }
        ]
    }


    ListView{
        id: bookmarksView
        model: bookmarksModel

        width: parent.width
        height: parent.height

        delegate: ListViewItemWithActions {
            label: title
            description: url
            showNext: true
            iconVisible: true
            iconColorized: false
            icon: favicon
            width: (parent != null) ? parent.width : 0
            height: Theme.itemHeightLarge

            onClicked: {
                console.log("Bookmarks - load web page: " + title + " " + url);

//                if (tabModel.rowCount === 0) {
                    tabModel.addTab(url)
//                } else {
//                    tabModel.changeTab(tabModel.currentIndex, url)
//                }

                if (stackView) {
                    stackView.pop()
                }

            }

            actions:[
                ActionButton {
                    iconSource: "image://theme/edit"
                    onClicked: {
                        editOldUrl = url
                        editTitleField.text = title
                        editUrlField.text = url
                        editOverlay.visible = true
                    }
                },
                ActionButton {
                    iconSource: "image://theme/times"
                    onClicked: {
                        bookmarksModel.removeFromBookmarks(url)
                    }
                }
            ]

        }
    }

    Rectangle {
        id: editOverlay
        anchors.fill: parent
        visible: false
        color: "#80000000"
        z: 10

        MouseArea { anchors.fill: parent; onClicked: editOverlay.visible = false }

        Rectangle {
            width: parent.width - Theme.itemSpacingLarge * 2
            height: editColumn.height + Theme.itemSpacingLarge * 2
            anchors.centerIn: parent
            color: Theme.backgroundColor
            radius: Theme.dp(4)

            Column {
                id: editColumn
                width: parent.width - Theme.itemSpacingLarge * 2
                anchors.centerIn: parent
                spacing: Theme.itemSpacingLarge

                Label { text: qsTr("Edit bookmark"); width: parent.width }

                TextField {
                    id: editTitleField
                    width: parent.width
                    placeholderText: qsTr("Title")
                }

                TextField {
                    id: editUrlField
                    width: parent.width
                    placeholderText: qsTr("URL")
                }

                Row {
                    spacing: Theme.itemSpacingLarge
                    anchors.horizontalCenter: parent.horizontalCenter
                    Button {
                        text: qsTr("Cancel")
                        onClicked: editOverlay.visible = false
                    }
                    Button {
                        text: qsTr("Save")
                        onClicked: {
                            bookmarksModel.updateBookmark(editOldUrl, editTitleField.text, editUrlField.text, addIcon)
                            editOverlay.visible = false
                        }
                    }
                }
            }
        }
    }

}
