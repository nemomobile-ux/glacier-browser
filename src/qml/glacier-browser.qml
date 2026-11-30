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

    BrowserSettings {
        id: browserSettings
    }

    WebEngineProfile {
        id: privateProfile
        offTheRecord: true
        storageName: "glacier-browser-private"
        onDownloadRequested: function(download) {
            download.accept()
        }
    }

    Binding {
        target: tabModel
        property: "defaultTabUrl"
        value: searchEngineModel.defaultHomeUrl
    }

}
