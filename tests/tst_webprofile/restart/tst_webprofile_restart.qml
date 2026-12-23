import QtQuick
import QtTest

import "../../../src/qml/components"

TestCase {
    name: "WebProfileRestart"
    width: 360
    height: 640
    when: windowShown

    WebContentView {
        id: normalTab
        anchors.fill: parent
    }

    // tst_webprofile.qml stored the value in the previous run.
    function test_valueKept() {
        normalTab.url = Qt.resolvedUrl("../storage.html")
        tryCompare(normalTab, "title", "stored: kept", 20000)
    }
}
