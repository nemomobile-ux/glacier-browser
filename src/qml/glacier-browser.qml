import QtQuick
import QtWebEngine
import Nemo.Controls
import org.glacier.browser

import "pages"

ApplicationWindow{
    id: main
    initialPage: MainPage{}
    contentOrientation: Screen.orientation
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
    }

    BrowserSettings {
        id: browserSettings
        downloadModel: downloadModel
    }

    WebEngineProfile {
        id: privateProfile
        offTheRecord: true
        storageName: "glacier-browser-private"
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
