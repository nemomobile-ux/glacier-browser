import QtQuick
import QtWebEngine
import Nemo.Controls
import Nemo.Notifications
import org.glacier.browser

import "pages"

ApplicationWindow{
    id: main
    initialPage: MainPage{}
//    allowedOrientations:  Qt.PortraitOrientation | Qt.LandscapeOrientation | Qt.InvertedLandscapeOrientation | Qt.InvertedPortraitOrientation


    HistoryModel{
        id: historyModel
    }

    TabModel{
        id: tabModel
    }

    BookmarksModel {
        id: bookmarksModel
    }

    SearchEngineModel {
        id: searchEngineModel
    }

    DownloadModel {
        id: downloadModel
        onDownloadFinished: function(fileName, success) {
            downloadProgressNotification.close()
            downloadNotification.summary = success ? qsTr("Download completed") : qsTr("Download failed")
            downloadNotification.body = fileName
            downloadNotification.progress = undefined
            downloadNotification.publish()
        }
        onDownloadProgress: function(fileName, received, total) {
            downloadProgressNotification.summary = qsTr("Downloading")
            downloadProgressNotification.body = fileName
            if (total > 0) {
                downloadProgressNotification.progress = received / total
            } else {
                downloadProgressNotification.progress = -1
            }
            downloadProgressNotification.publish()
        }
    }

    Notification {
        id: downloadNotification
        appName: qsTr("Browser")
    }

    Notification {
        id: downloadProgressNotification
        appName: qsTr("Browser")
        itemCount: 1
    }

    Connections {
        target: typeof browserAdaptor !== "undefined" ? browserAdaptor : null
        function onTransferCancelRequested(transferId) { downloadModel.cancelByTransferId(transferId) }
        function onTransferRestartRequested(transferId) { downloadModel.restartByTransferId(transferId) }
    }

    BrowserSettings {
        id: browserSettings
        downloadModel: downloadModel
    }

    WebEngineProfile {
        id: privateProfile
        offTheRecord: true
        storageName: "glacier-browser-private"
        // BrowserSettings sets these on the default profile
        httpUserAgent: WebEngine.defaultProfile.httpUserAgent
        downloadPath: WebEngine.defaultProfile.downloadPath
        onDownloadRequested: function(download) {
            downloadModel.addDownload(download)
        }
    }

    Binding {
        target: tabModel
        property: "defaultTabUrl"
        value: searchEngineModel.defaultHomeUrl
    }

    function openUrl(url) {
        var value = (url || "").toString()
        if (value.length === 0) return
        tabModel.addTab(value)
        main.raise()
        main.requestActivate()
    }

}
