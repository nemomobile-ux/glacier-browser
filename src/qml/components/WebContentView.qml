import QtQuick
import QtWebEngine

import Nemo
import Nemo.Controls

Item {
    id: webWrapper

    property string url
    property int tabIndex: -1
    property string _lastRequestedUrl: ""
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

        return "https://duckduckgo.com/?q=" + encodeURIComponent(value) + "&t=nemomobile&ia=web"
    }

    function loadUrl(inputUrl) {
        var normalized = normalizeUrl(inputUrl)
        if (normalized.length === 0 || normalized === _lastRequestedUrl) {
            return
        }

        _lastRequestedUrl = normalized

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
    }

    Component.onCompleted: {
        if (url.length > 0) {
            loadUrl(url)
        }
    }
}
