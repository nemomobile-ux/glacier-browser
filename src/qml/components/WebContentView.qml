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
    property bool isPrivate: false
    property var webProfile: (typeof WebEngineProfile !== "undefined" && WebEngineProfile.defaultProfile) ? WebEngineProfile.defaultProfile : null
    property bool contextMenuVisible: false
    property string contextLinkUrl: ""
    property string contextSelectedText: ""
    property string contextMediaUrl: ""
    property bool contextIsImage: false
    property string openSearchUrl: ""
    property bool permissionVisible: false
    property var pendingPermissionOrigin
    property int pendingPermissionFeature: -1
    property bool certErrorVisible: false
    property var pendingCertError: null
    property string certErrorText: ""
    property alias title: realWeb.title
    property alias canGoBack: realWeb.canGoBack
    property alias webView: realWeb
    readonly property bool recentlyAudible: (typeof realWeb.recentlyAudible !== "undefined") ? realWeb.recentlyAudible : false

    signal findRequested()
    signal bookmarkRequested(string url, string title, var icon)
    property alias icon: realWeb.icon
    property alias loading: realWeb.loading
    property alias loadProgress: realWeb.loadProgress
    function goBackPage() {
        if (realWeb.canGoBack) Qt.callLater(function() { if (realWeb && realWeb.canGoBack) realWeb.goBack() })
    }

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

        if (typeof searchEngineModel !== "undefined" && searchEngineModel.resolveInput) {
            return searchEngineModel.resolveInput(value)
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

    function findInPage(text, backward) {
        realWeb.findText(text, backward ? WebEngineView.FindBackward : 0)
    }

    function stopFind() {
        realWeb.findText("")
    }

    function captureThumb() {
        if (webWrapper.tabIndex < 0 || !realWeb || realWeb.width <= 0 || realWeb.height <= 0) return
        realWeb.grabToImage(function(result) {
            var dir = tabModel.thumbDir()
            var path = dir + "/tab-" + webWrapper.tabIndex + ".png"
            result.saveToFile(path)
            tabModel.setTabThumb(webWrapper.tabIndex, "file://" + path)
        })
    }

    onUrlChanged: {
        if (url.length > 0 && url !== _lastRequestedUrl) {
            loadUrl(url)
        }
    }

    onVisibleChanged: {
        if (!visible) {
            captureThumb()
            if (realWeb.lifecycleState !== undefined && WebEngineView.LifecycleState)
                realWeb.lifecycleState = WebEngineView.LifecycleState.Frozen
        } else {
            if (realWeb.lifecycleState !== undefined && WebEngineView.LifecycleState)
                realWeb.lifecycleState = WebEngineView.LifecycleState.Active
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
        profile: (webWrapper.webProfile !== undefined && webWrapper.webProfile !== null)
                 ? webWrapper.webProfile
                 : ((typeof WebEngineProfile !== "undefined" && WebEngineProfile.defaultProfile) ? WebEngineProfile.defaultProfile : null)

        // The built-in PDF viewer is a plugin: without plugins a PDF link only downloads the file. Set after the
        // profile binding: a settings binding here would set up the profile first and setProfile(null) crashes.
        Component.onCompleted: settings.pluginsEnabled = true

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

        onTitleChanged: {
            if (webWrapper.tabIndex >= 0) {
                var idx = webWrapper.tabIndex
                var iconUrl = realWeb.icon ? realWeb.icon.toString() : ""
                Qt.callLater(function() { tabModel.setTabMeta(idx, realWeb.title, iconUrl) })
            }
        }

        onIconChanged: {
            if (webWrapper.tabIndex >= 0) {
                var idx = webWrapper.tabIndex
                var iconUrl = realWeb.icon ? realWeb.icon.toString() : ""
                Qt.callLater(function() { tabModel.setTabMeta(idx, realWeb.title, iconUrl) })
            }
        }

        onLoadingChanged: function(loadRequest) {
            if (!loading && realWeb.url.toString().length > 0) {
                if (!webWrapper.isPrivate) {
                    var pageTitle = realWeb.title.length > 0 ? realWeb.title : realWeb.url.toString()
                    historyModel.insertToHistory(realWeb.url.toString(), pageTitle)
                }
                realWeb.runJavaScript(
                    "(function(){var l=document.querySelector('link[rel=\"search\"][type=\"application/opensearchdescription+xml\"]'); return l ? l.href : '';})()",
                    function(result) { webWrapper.openSearchUrl = result ? result.toString() : "" }
                )
                Qt.callLater(function() { webWrapper.captureThumb() })
            } else if (loading) {
                webWrapper.openSearchUrl = ""
            }
        }

        onRenderProcessTerminated: function(terminationStatus, exitCode) {
            console.warn("Web render process terminated", terminationStatus, exitCode)
            webWrapper.tabCrashed = true
        }

        onContextMenuRequested: function(request) {
            request.accepted = true
            webWrapper.contextLinkUrl = request.linkUrl ? request.linkUrl.toString() : ""
            webWrapper.contextSelectedText = request.selectedText || ""
            webWrapper.contextMediaUrl = request.mediaUrl ? request.mediaUrl.toString() : ""
            webWrapper.contextIsImage = (request.mediaType !== undefined && request.mediaType === 1)
            webWrapper.contextMenuVisible = true
        }

        onFeaturePermissionRequested: function(securityOrigin, feature) {
            var origin = securityOrigin.scheme + "://" + securityOrigin.host
            var stored = (typeof browserSettings !== "undefined") ? browserSettings.sitePermission(origin, feature) : -1
            if (stored === 1) {
                realWeb.grantFeaturePermission(securityOrigin, feature, true)
                return
            }
            if (stored === 0) {
                realWeb.grantFeaturePermission(securityOrigin, feature, false)
                return
            }
            webWrapper.pendingPermissionOrigin = securityOrigin
            webWrapper.pendingPermissionFeature = feature
            webWrapper.permissionVisible = true
        }

        onCertificateError: function(error) {
            console.warn("Certificate error:", error.description)
            if (error.overridable) {
                error.defer()
                webWrapper.pendingCertError = error
                webWrapper.certErrorText = error.description || error.url.toString()
                webWrapper.certErrorVisible = true
            } else {
                webWrapper.pendingCertError = null
                webWrapper.certErrorText = error.description || error.url.toString()
                webWrapper.certErrorVisible = true
                error.rejectCertificate()
            }
        }

        onNavigationRequested: function(request) {
            var scheme = request.url.toString().split(":")[0].toLowerCase()
            var internal = ["http", "https", "file", "about", "blob", "data", "qrc"]
            if (internal.indexOf(scheme) === -1) {
                request.reject()
                Qt.openUrlExternally(request.url)
            }
        }

        onNewWindowRequested: function(request) {
            var targetUrl = request.requestedUrl.toString()
            if (targetUrl.length === 0) return
            var scheme = targetUrl.split(":")[0].toLowerCase()
            var internal = ["http", "https", "file", "about", "blob", "data"]
            if (internal.indexOf(scheme) === -1) {
                Qt.openUrlExternally(request.requestedUrl)
                return
            }
            tabModel.addTab(targetUrl, webWrapper.isPrivate)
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

    Rectangle {
        anchors.fill: parent
        visible: webWrapper.contextMenuVisible
        color: "#80000000"
        z: 4

        MouseArea {
            anchors.fill: parent
            onClicked: webWrapper.contextMenuVisible = false
        }

        Rectangle {
            width: parent.width - Theme.itemSpacingLarge * 2
            anchors.centerIn: parent
            radius: Theme.dp(4)
            color: Theme.backgroundColor
            height: menuColumn.height + Theme.itemSpacingLarge * 2

            Column {
                id: menuColumn
                width: parent.width - Theme.itemSpacingLarge * 2
                anchors.centerIn: parent
                spacing: Theme.itemSpacingSmall

                Label {
                    width: parent.width
                    visible: webWrapper.contextLinkUrl.length > 0
                    text: qsTr("Open link in new tab")
                    MouseArea { anchors.fill: parent; onClicked: { tabModel.addTab(webWrapper.contextLinkUrl, false, true); webWrapper.contextMenuVisible = false } }
                }
                Label {
                    width: parent.width
                    visible: webWrapper.contextLinkUrl.length > 0
                    text: qsTr("Open link in background tab")
                    MouseArea { anchors.fill: parent; onClicked: { tabModel.addTab(webWrapper.contextLinkUrl, false, false); webWrapper.contextMenuVisible = false } }
                }
                Label {
                    width: parent.width
                    visible: webWrapper.contextLinkUrl.length > 0
                    text: qsTr("Open link in private tab")
                    MouseArea { anchors.fill: parent; onClicked: { tabModel.addTab(webWrapper.contextLinkUrl, true, true); webWrapper.contextMenuVisible = false } }
                }
                Label {
                    width: parent.width
                    visible: webWrapper.contextLinkUrl.length > 0
                    text: qsTr("Copy link address")
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            realWeb.triggerWebAction(WebEngineView.CopyLinkToClipboard)
                            webWrapper.contextMenuVisible = false
                        }
                    }
                }
                Label {
                    width: parent.width
                    visible: webWrapper.contextLinkUrl.length > 0
                    text: qsTr("Share link")
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            var linkUrl = webWrapper.contextLinkUrl
                            webWrapper.contextMenuVisible = false
                            if (typeof browserSettings !== "undefined")
                                browserSettings.share(linkUrl, "")
                            webWrapper.showToast(qsTr("Link copied"))
                        }
                    }
                }
                Label {
                    width: parent.width
                    visible: webWrapper.contextIsImage && webWrapper.contextMediaUrl.length > 0
                    text: qsTr("Open image in new tab")
                    MouseArea { anchors.fill: parent; onClicked: { tabModel.addTab(webWrapper.contextMediaUrl, false); webWrapper.contextMenuVisible = false } }
                }
                Label {
                    width: parent.width
                    visible: webWrapper.contextIsImage && webWrapper.contextMediaUrl.length > 0
                    text: qsTr("Copy image address")
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            realWeb.triggerWebAction(WebEngineView.CopyImageUrlToClipboard)
                            webWrapper.contextMenuVisible = false
                        }
                    }
                }
                Label {
                    width: parent.width
                    visible: webWrapper.contextSelectedText.length > 0
                    text: qsTr("Copy text")
                    MouseArea { anchors.fill: parent; onClicked: { realWeb.triggerWebAction(WebEngineView.Copy); webWrapper.contextMenuVisible = false } }
                }
                Label {
                    width: parent.width
                    text: qsTr("Add to bookmarks")
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            webWrapper.contextMenuVisible = false
                            webWrapper.bookmarkRequested(realWeb.url.toString(), realWeb.title, realWeb.icon)
                        }
                    }
                }
                Label {
                    width: parent.width
                    text: qsTr("Find on page")
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            webWrapper.contextMenuVisible = false
                            webWrapper.findRequested()
                        }
                    }
                }
                Label {
                    width: parent.width
                    visible: webWrapper.openSearchUrl.length > 0
                    text: qsTr("Add search engine")
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            searchEngineModel.addEngineFromOpenSearchUrl(webWrapper.openSearchUrl)
                            webWrapper.contextMenuVisible = false
                        }
                    }
                }
                Label {
                    width: parent.width
                    text: qsTr("Copy page URL")
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            webWrapper.contextMenuVisible = false
                            if (typeof browserSettings !== "undefined") browserSettings.copyToClipboard(realWeb.url.toString())
                            webWrapper.showToast(qsTr("Link copied"))
                        }
                    }
                }
                Label {
                    width: parent.width
                    text: qsTr("Share page")
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            var pageUrl = realWeb.url.toString()
                            webWrapper.contextMenuVisible = false
                            if (typeof browserSettings !== "undefined")
                                browserSettings.share(pageUrl, realWeb.title)
                            webWrapper.showToast(qsTr("Page link copied"))
                        }
                    }
                }
                Label {
                    width: parent.width
                    text: qsTr("Reload")
                    MouseArea { anchors.fill: parent; onClicked: { realWeb.reload(); webWrapper.contextMenuVisible = false } }
                }
                Label {
                    width: parent.width
                    text: realWeb.canGoBack ? qsTr("Go back") : ""
                    visible: realWeb.canGoBack
                    MouseArea { anchors.fill: parent; onClicked: { realWeb.goBack(); webWrapper.contextMenuVisible = false } }
                }
                Label {
                    width: parent.width
                    text: realWeb.canGoForward ? qsTr("Go forward") : ""
                    visible: realWeb.canGoForward
                    MouseArea { anchors.fill: parent; onClicked: { realWeb.goForward(); webWrapper.contextMenuVisible = false } }
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: webWrapper.permissionVisible
        color: "#80000000"
        z: 5

        MouseArea {
            anchors.fill: parent
            onClicked: {
                var origin = webWrapper.pendingPermissionOrigin ? (webWrapper.pendingPermissionOrigin.scheme + "://" + webWrapper.pendingPermissionOrigin.host) : ""
                if (origin.length > 0 && typeof browserSettings !== "undefined")
                    browserSettings.setSitePermission(origin, webWrapper.pendingPermissionFeature, false)
                realWeb.grantFeaturePermission(webWrapper.pendingPermissionOrigin, webWrapper.pendingPermissionFeature, false)
                webWrapper.permissionVisible = false
            }
        }

        Rectangle {
            width: parent.width - Theme.itemSpacingLarge * 2
            anchors.centerIn: parent
            radius: Theme.dp(4)
            color: Theme.backgroundColor
            height: permColumn.height + Theme.itemSpacingLarge * 2

            Column {
                id: permColumn
                width: parent.width - Theme.itemSpacingLarge * 2
                anchors.centerIn: parent
                spacing: Theme.itemSpacingLarge

                Label {
                    width: parent.width
                    wrapMode: Text.WordWrap
                    text: qsTr("Allow this site to use the requested feature?")
                }

                Row {
                    spacing: Theme.itemSpacingLarge
                    anchors.horizontalCenter: parent.horizontalCenter
                    Button {
                        text: qsTr("Deny")
                        onClicked: {
                            var origin = webWrapper.pendingPermissionOrigin ? (webWrapper.pendingPermissionOrigin.scheme + "://" + webWrapper.pendingPermissionOrigin.host) : ""
                            if (origin.length > 0 && typeof browserSettings !== "undefined")
                                browserSettings.setSitePermission(origin, webWrapper.pendingPermissionFeature, false)
                            realWeb.grantFeaturePermission(webWrapper.pendingPermissionOrigin, webWrapper.pendingPermissionFeature, false)
                            webWrapper.permissionVisible = false
                        }
                    }
                    Button {
                        text: qsTr("Allow")
                        onClicked: {
                            var origin = webWrapper.pendingPermissionOrigin ? (webWrapper.pendingPermissionOrigin.scheme + "://" + webWrapper.pendingPermissionOrigin.host) : ""
                            if (origin.length > 0 && typeof browserSettings !== "undefined")
                                browserSettings.setSitePermission(origin, webWrapper.pendingPermissionFeature, true)
                            realWeb.grantFeaturePermission(webWrapper.pendingPermissionOrigin, webWrapper.pendingPermissionFeature, true)
                            webWrapper.permissionVisible = false
                        }
                    }
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: webWrapper.certErrorVisible
        color: Theme.backgroundColor
        z: 6

        Column {
            anchors.centerIn: parent
            width: parent.width - Theme.itemSpacingLarge * 4
            spacing: Theme.itemSpacingLarge

            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontSizeLarge
                text: qsTr("Security certificate error")
            }

            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: webWrapper.certErrorText
            }

            Row {
                spacing: Theme.itemSpacingLarge
                anchors.horizontalCenter: parent.horizontalCenter

                Button {
                    text: qsTr("Go back")
                    onClicked: {
                        webWrapper.certErrorVisible = false
                        if (webWrapper.pendingCertError && webWrapper.pendingCertError.rejectCertificate)
                            webWrapper.pendingCertError.rejectCertificate()
                        webWrapper.pendingCertError = null
                        if (realWeb.canGoBack) realWeb.goBack()
                    }
                }

                Button {
                    visible: webWrapper.pendingCertError !== null && webWrapper.pendingCertError.overridable
                    text: qsTr("Proceed anyway")
                    onClicked: {
                        webWrapper.certErrorVisible = false
                        if (webWrapper.pendingCertError && webWrapper.pendingCertError.acceptCertificate)
                            webWrapper.pendingCertError.acceptCertificate()
                        webWrapper.pendingCertError = null
                    }
                }
            }
        }
    }

    Timer {
        id: toastTimer
        interval: 2000
        onTriggered: toastLabel.visible = false
    }

    Rectangle {
        id: toastLabel
        visible: false
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Theme.itemSpacingLarge * 2
        z: 20
        radius: Theme.dp(4)
        color: Theme.backgroundAccentColor
        height: toastText.height + Theme.itemSpacingSmall * 2
        width: Math.min(parent.width - Theme.itemSpacingLarge * 2, toastText.implicitWidth + Theme.itemSpacingLarge * 2)

        property alias text: toastText.text

        Label {
            id: toastText
            anchors.centerIn: parent
            width: parent.width - Theme.itemSpacingLarge * 2
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.fontSizeSmall
        }
    }

    function showToast(msg) {
        toastLabel.text = msg
        toastLabel.visible = true
        toastTimer.restart()
    }
}
