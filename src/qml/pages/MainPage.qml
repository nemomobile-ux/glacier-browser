import QtQuick
import QtWebEngine
import Nemo
import Nemo.Controls

import "../components"

Page {
    id: mainPage

    property bool findVisible: false
    property string suggestionQuery: ""
    property var tabSuggestions: []

    function updateTabSuggestions(query) {
        var q = (query || "").toLowerCase().trim()
        if (q.length < 2) {
            tabSuggestions = []
            return
        }
        var results = []
        for (var i = 0; i < tabModel.rowCount; i++) {
            var idx = tabModel.index(i, 0)
            var url = String(tabModel.data(idx, 256) || "")
            var title = tabModel.data(idx, 258) || ""
            if (url.toLowerCase().indexOf(q) !== -1 || title.toLowerCase().indexOf(q) !== -1) {
                results.push({ tabIndex: i, title: title.length > 0 ? title : url, url: url })
            }
            if (results.length >= 5) break
        }
        tabSuggestions = results
    }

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

        onAddressLineTextChanged: {
            mainPage.suggestionQuery = addressLine.addressLineText
            mainPage.updateTabSuggestions(addressLine.addressLineText)
        }

        onBackRequested: {
            var ldr = tabRepeater.itemAt(tabModel.currentIndex)
            if (ldr && ldr.item && ldr.item.goBackPage) ldr.item.goBackPage()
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
        visible: searchSuggestion.visible || tabSuggestionsList.visible || historySearch.count > 0 || (bookmarksSearch.count > 0 && bookmarksModel.filter.length > 0)

        Rectangle {
            anchors.fill: parent
            color: Theme.backgroundColor
            z: -1
        }

        ListViewItemWithActions {
            id: searchSuggestion
            width: parent.width
            height: visible ? Theme.itemHeightLarge : 0
            visible: mainPage.suggestionQuery.trim().length > 0
                     && !mainPage.suggestionQuery.trim().startsWith("http")
                     && addressLine.inputActive
            label: qsTr("Search for \"%1\"").arg(mainPage.suggestionQuery.trim())
            description: (typeof searchEngineModel !== "undefined" && searchEngineModel.defaultSearchUrl) ? searchEngineModel.defaultSearchUrl : ""
            showNext: true
            iconVisible: false
            onClicked: {
                var q = mainPage.suggestionQuery.trim()
                if (tabModel.currentIndex >= 0) tabModel.changeTab(tabModel.currentIndex, q)
                else tabModel.addTab(q)
                historyModel.searchClear()
                bookmarksModel.filter = ""
                addressLine.focus = false
            }
        }

        ListView {
            id: tabSuggestionsList
            width: parent.width
            height: Math.min(contentHeight, (parent.parent.height - addressLine.height - findBar.height) * 0.25)
            interactive: contentHeight > height
            visible: mainPage.tabSuggestions.length > 0 && addressLine.inputActive
            model: mainPage.tabSuggestions

            delegate: ListViewItemWithActions {
                width: (parent != null) ? parent.width : 0
                height: Theme.itemHeightLarge
                label: modelData.title
                description: qsTr("Switch to tab") + " · " + modelData.url
                showNext: true
                iconVisible: false
                onClicked: {
                    tabModel.currentIndex = modelData.tabIndex
                    historyModel.searchClear()
                    bookmarksModel.filter = ""
                    addressLine.focus = false
                }
            }
        }

        ListView {
            id: historySearch
            model: historyModel
            width: parent.width
            height: Math.min(contentHeight, (parent.parent.height - addressLine.height - findBar.height) * 0.35)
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
            height: Math.min(contentHeight, (parent.parent.height - addressLine.height - findBar.height) * 0.25)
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
                onCanGoBackChanged: if (index === tabModel.currentIndex) mainPage.updateCanGoBack()
                Component.onCompleted: if (index === tabModel.currentIndex) mainPage.updateCanGoBack()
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

    Rectangle {
        id: securityOverlay
        anchors.fill: parent
        visible: false
        color: "#80000000"
        z: 20

        MouseArea { anchors.fill: parent; onClicked: securityOverlay.visible = false }

        Rectangle {
            width: parent.width - Theme.itemSpacingLarge * 2
            height: securityCol.height + Theme.itemSpacingLarge * 2
            anchors.centerIn: parent
            color: Theme.backgroundColor
            radius: Theme.dp(4)

            Column {
                id: securityCol
                width: parent.width - Theme.itemSpacingLarge * 2
                anchors.centerIn: parent
                spacing: Theme.itemSpacingLarge

                Label {
                    width: parent.width
                    font.pixelSize: Theme.fontSizeLarge
                    text: addressLine.secure ? qsTr("Connection is secure") : qsTr("Connection is not secure")
                }

                Label {
                    width: parent.width
                    wrapMode: Text.WordWrap
                    font.pixelSize: Theme.fontSizeSmall
                    text: addressLine.addressLineText
                }

                Label {
                    width: parent.width
                    wrapMode: Text.WordWrap
                    font.pixelSize: Theme.fontSizeSmall
                    visible: !addressLine.secure
                    text: qsTr("Information you enter on this site may not be private.")
                }

                Button {
                    text: qsTr("Close")
                    anchors.horizontalCenter: parent.horizontalCenter
                    onClicked: securityOverlay.visible = false
                }
            }
        }
    }

    Connections {
        target: addressLine
        function onSecurityInfoRequested() { securityOverlay.visible = true }
    }

    Binding {
        target: addressLine; property: "addressLineText";
        when: !addressLine.inputActive
        restoreMode: Binding.RestoreNone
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

    function updateCanGoBack() {
        var ldr = tabRepeater.itemAt(tabModel.currentIndex)
        addressLine.canGoBack = (ldr && ldr.item) ? ldr.item.canGoBack : false
    }

    Connections {
        target: tabModel
        function onCurrentIndexChanged() { mainPage.updateCanGoBack() }
    }

    Connections {
        target: typeof downloadModel !== "undefined" ? downloadModel : null
        function onDownloadFinished(fileName, path, success) {
            if (success && typeof browserSettings !== "undefined" && browserSettings.openAfterDownload) {
                Qt.openUrlExternally("file://" + path)
            }
        }
    }

    Connections {
        target: typeof browserSettings !== "undefined" ? browserSettings : null
        function onDownloadPromptRequested(suggestedName, suggestedDir, mimeType) {
            downloadPromptName.text = suggestedName
            downloadPromptDir.text = suggestedDir
            downloadPromptMime.text = mimeType
            downloadPrompt.visible = true
            downloadPromptName.forceActiveFocus()
        }
    }

    Rectangle {
        id: downloadPrompt
        anchors.fill: parent
        visible: false
        color: "#80000000"
        z: 20

        MouseArea { anchors.fill: parent; onClicked: {} }

        Rectangle {
            width: parent.width - Theme.itemSpacingLarge * 2
            height: downloadPromptColumn.height + Theme.itemSpacingLarge * 2
            anchors.centerIn: parent
            color: Theme.backgroundColor
            radius: Theme.dp(4)

            Column {
                id: downloadPromptColumn
                width: parent.width - Theme.itemSpacingLarge * 2
                anchors.centerIn: parent
                spacing: Theme.itemSpacingLarge

                Label { text: qsTr("Save download"); width: parent.width; font.pixelSize: Theme.fontSizeMedium }

                Label {
                    id: downloadPromptMime
                    width: parent.width
                    font.pixelSize: Theme.fontSizeSmall
                    color: Theme.textColor
                    visible: text.length > 0
                }

                TextField {
                    id: downloadPromptName
                    width: parent.width
                    placeholderText: qsTr("File name")
                }

                TextField {
                    id: downloadPromptDir
                    width: parent.width
                    placeholderText: qsTr("Download directory")
                }

                Row {
                    spacing: Theme.itemSpacingLarge
                    anchors.horizontalCenter: parent.horizontalCenter
                    Button {
                        text: qsTr("Cancel")
                        onClicked: {
                            downloadPrompt.visible = false
                            if (typeof browserSettings !== "undefined") browserSettings.rejectPendingDownload()
                        }
                    }
                    Button {
                        text: qsTr("Save")
                        onClicked: {
                            downloadPrompt.visible = false
                            if (typeof browserSettings !== "undefined")
                                browserSettings.acceptPendingDownload(downloadPromptDir.text, downloadPromptName.text)
                        }
                    }
                }
            }
        }
    }

    Loader {
        id: mprisLoader
        active: true
        source: Qt.resolvedUrl("../components/BrowserMpris.qml")
        onStatusChanged: if (status === Loader.Error) console.log("BrowserMpris not available")
    }

    Binding {
        target: mprisLoader.item
        property: "browserWindow"
        value: mainPage.Window.window
        when: mprisLoader.status === Loader.Ready
    }

    Binding {
        target: mprisLoader.item
        property: "activeWebView"
        value: {
            var ldr = tabRepeater.itemAt(tabModel.currentIndex)
            return (ldr && ldr.item) ? ldr.item.webView : null
        }
        when: mprisLoader.status === Loader.Ready
    }

    Component.onCompleted: updateCanGoBack()




}
