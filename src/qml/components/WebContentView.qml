import QtQuick
import QtWebEngine

import Nemo
import Nemo.Controls

Item {
    id: webWrapper

    property string url
    property int tabIndex: -1
    property string _lastRequestedUrl: ""
    property bool tabCrashed: false
    property alias title: realWeb.title
    property alias icon: realWeb.icon
    property alias loading: realWeb.loading
    property alias loadProgress: realWeb.loadProgress

    function normalizeUrl(inputUrl) {
        var value = (inputUrl || "").toString().trim()
        if (value.length === 0) {
            return ""
        }

        var schemaFullUrl = /^(http|https|file):\/\/.+/
        var schemaShortUrl = /^[A-Za-z0-9.-]+\.[A-Za-z]{2,}([/:?#].*)?$/

        if (schemaFullUrl.test(value)) {
            return value
        }
        if (schemaShortUrl.test(value)) {
            return "https://" + value
        }

        if (typeof searchEngineModel !== "undefined" && searchEngineModel.searchUrl) {
            return searchEngineModel.searchUrl(value)
        }
        return "https://duckduckgo.com/?q=" + encodeURIComponent(value) + "&t=nemomobile&ia=web"
    }

    function loadUrl(inputUrl) {
        var normalized = normalizeUrl(inputUrl)
        if (normalized.length === 0 || normalized === _lastRequestedUrl) {
            return
        }

        _lastRequestedUrl = normalized
        tabCrashed = false

        if (tabIndex >= 0) {
            var idx = tabIndex
            Qt.callLater(function() { tabModel.changeTab(idx, normalized) })
        }

        if (realWeb.url.toString() !== normalized) {
            realWeb.url = normalized
        }
    }

    onUrlChanged: {
        if (url.length > 0 && url !== _lastRequestedUrl) {
            loadUrl(url)
        }
    }

    ProgressBar {
        anchors.top: parent.top
        width: parent.width
        height: Theme.itemHeightExtraSmall / 2
        value: realWeb.loadProgress / 100
        visible: realWeb.loading
        z: 2
    }

    WebEngineView {
        id: realWeb
        anchors.fill: parent

        onUrlChanged: {
            var currentUrl = realWeb.url.toString()
            if (currentUrl.length === 0) {
                return
            }
            webWrapper._lastRequestedUrl = currentUrl
            if (webWrapper.tabIndex >= 0) {
                var idx = webWrapper.tabIndex
                Qt.callLater(function() { tabModel.changeTab(idx, currentUrl) })
            }
        }

        onLoadingChanged: function(loadRequest) {
            if (!loading && realWeb.url.toString().length > 0) {
                var pageTitle = realWeb.title.length > 0 ? realWeb.title : realWeb.url.toString()
                historyModel.insertToHistory(realWeb.url.toString(), pageTitle)
            }
        }

        onRenderProcessTerminated: function(terminationStatus, exitCode) {
            console.warn("Web render process terminated", terminationStatus, exitCode)
            webWrapper.tabCrashed = true
        }
    }

    Component.onCompleted: {
        if (url.length > 0) {
            loadUrl(url)
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: webWrapper.tabCrashed
        color: Theme.backgroundColor
        z: 3

        Column {
            anchors.centerIn: parent
            width: parent.width - Theme.itemSpacingLarge * 4
            spacing: Theme.itemSpacingLarge

            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: qsTr("Page is not responding")
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Reload")
                onClicked: {
                    webWrapper.tabCrashed = false
                    realWeb.reload()
                }
            }
        }
    }
}
