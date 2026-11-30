import QtQuick
import Nemo
import Nemo.Controls

Page {
    id: searchEnginesPage

    property int editIndex: -1

    headerTools: HeaderToolsLayout {
        id: tools
        title: qsTr("Search engines")
        showBackButton: true
        tools: [
            ToolButton {
                iconSource: "image://theme/plus"
                onClicked: {
                    searchEnginesPage.editIndex = -1
                    nameField.text = ""
                    urlField.text = ""
                    keywordField.text = ""
                    addDialog.visible = true
                }
            }
        ]
    }

    ListView {
        id: enginesView
        model: searchEngineModel
        clip: true

        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }

        delegate: ListViewItemWithActions {
            label: name
            description: urlTemplate + (keyword && keyword.length > 0 ? "\n" + qsTr("Keyword: %1").arg(keyword) : "")
            showNext: false
            iconVisible: false
            selected: index === searchEngineModel.defaultIndex
            width: (parent != null) ? parent.width : 0
            height: Theme.itemHeightExtraLarge

            onClicked: {
                searchEngineModel.setDefaultIndex(index)
            }

            actions: [
                ActionButton {
                    iconSource: "image://theme/angle-up"
                    visible: index > 0
                    onClicked: searchEngineModel.moveEngine(index, index - 1)
                },
                ActionButton {
                    iconSource: "image://theme/angle-down"
                    visible: index < enginesView.count - 1
                    onClicked: searchEngineModel.moveEngine(index, index + 1)
                },
                ActionButton {
                    iconSource: "image://theme/edit"
                    onClicked: {
                        searchEnginesPage.editIndex = index
                        nameField.text = name
                        urlField.text = urlTemplate
                        keywordField.text = keyword
                        addDialog.visible = true
                    }
                },
                ActionButton {
                    iconSource: "image://theme/times"
                    visible: enginesView.count > 1
                    onClicked: searchEngineModel.removeEngine(index)
                }
            ]
        }
    }

    Rectangle {
        id: addDialog
        anchors.fill: parent
        visible: false
        color: Theme.backgroundColor
        z: 10

        Flickable {
            anchors.fill: parent
            contentHeight: dialogColumn.height + Theme.itemSpacingLarge * 2
            clip: true

            Column {
                id: dialogColumn
                width: parent.width - Theme.itemSpacingLarge * 2
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.topMargin: Theme.itemSpacingLarge
                spacing: Theme.itemSpacingLarge

                Label {
                    width: parent.width
                    text: searchEnginesPage.editIndex >= 0 ? qsTr("Edit search engine") : qsTr("Add search engine")
                    font.pixelSize: Theme.fontSizeLarge
                }

                TextField {
                    id: nameField
                    width: parent.width
                    placeholderText: qsTr("Name")
                }

                TextField {
                    id: urlField
                    width: parent.width
                    placeholderText: qsTr("Search URL (%s for query)")
                    inputMethodHints: Qt.ImhNoAutoUppercase
                }

                TextField {
                    id: keywordField
                    width: parent.width
                    placeholderText: qsTr("Keyword (optional)")
                    inputMethodHints: Qt.ImhNoAutoUppercase
                }

                Label {
                    width: parent.width
                    wrapMode: Text.WordWrap
                    font.pixelSize: Theme.fontSizeTiny
                    visible: searchEnginesPage.editIndex < 0
                    text: qsTr("For OpenSearch plugin XML, paste URL below and press Import.")
                }

                TextField {
                    id: openSearchUrlField
                    width: parent.width
                    visible: searchEnginesPage.editIndex < 0
                    placeholderText: qsTr("OpenSearch XML URL")
                    inputMethodHints: Qt.ImhNoAutoUppercase
                }

                Button {
                    text: qsTr("Import OpenSearch")
                    visible: searchEnginesPage.editIndex < 0
                    anchors.horizontalCenter: parent.horizontalCenter
                    onClicked: {
                        if (openSearchUrlField.text.length > 0) {
                            searchEngineModel.addEngineFromOpenSearchUrl(openSearchUrlField.text)
                        }
                    }
                }

                Row {
                    spacing: Theme.itemSpacingLarge
                    anchors.horizontalCenter: parent.horizontalCenter

                    Button {
                        text: searchEnginesPage.editIndex >= 0 ? qsTr("Save") : qsTr("Add")
                        onClicked: {
                            if (searchEnginesPage.editIndex >= 0) {
                                searchEngineModel.updateEngine(searchEnginesPage.editIndex, nameField.text, urlField.text, keywordField.text)
                            } else {
                                searchEngineModel.addEngine(nameField.text, urlField.text, keywordField.text)
                            }
                            nameField.text = ""
                            urlField.text = ""
                            keywordField.text = ""
                            addDialog.visible = false
                            searchEnginesPage.editIndex = -1
                        }
                    }

                    Button {
                        text: qsTr("Cancel")
                        onClicked: {
                            addDialog.visible = false
                            searchEnginesPage.editIndex = -1
                        }
                    }
                }
            }
        }
    }

    Connections {
        target: searchEngineModel
        function onOpenSearchImportFinished(success, name) {
            if (success) {
                openSearchUrlField.text = ""
                addDialog.visible = false
                searchEnginesPage.editIndex = -1
            }
        }
    }
}
