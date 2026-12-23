import QtQuick
import QtTest
import QtWebEngine

import "../../src/qml/components"

TestCase {
    name: "WebProfile"
    width: 360
    height: 640
    when: windowShown

    // As in glacier-browser.qml.
    WebEngineProfile {
        id: privateProfile
        offTheRecord: true
        storageName: "glacier-browser-private"
    }

    WebContentView {
        id: normalTab
        width: 360
        height: 320
    }

    WebContentView {
        id: privateTab
        y: 320
        width: 360
        height: 320
        isPrivate: true
        webProfile: privateProfile
    }

    function test_normalTabUsesPersistentDefaultProfile() {
        compare(normalTab.webProfile, WebEngine.defaultProfile)
        compare(normalTab.webView.profile, WebEngine.defaultProfile)
        compare(normalTab.webView.profile.offTheRecord, false)
        compare(normalTab.webView.profile.storageName, "Default")
    }

    function test_privateTabIsOffTheRecord() {
        compare(privateTab.webView.profile, privateProfile)
        compare(privateTab.webView.profile.offTheRecord, true)
    }

    // restart/tst_webprofile_restart.qml checks in a new process that the value is still there.
    function test_storeValue() {
        normalTab.url = Qt.resolvedUrl("storage.html")
        tryCompare(normalTab, "title", "stored: null", 20000)
        privateTab.url = Qt.resolvedUrl("storage.html")
        tryCompare(privateTab, "title", "stored: null", 20000)
    }
}
