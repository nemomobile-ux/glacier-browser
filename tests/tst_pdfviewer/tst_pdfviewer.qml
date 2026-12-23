import QtQuick
import QtTest

import "../../src/qml/components"

TestCase {
    id: testCase
    name: "PdfViewer"
    width: 360
    height: 640
    when: windowShown

    property int downloadCount: 0

    WebContentView {
        id: view
        anchors.fill: parent
        isPrivate: true
    }

    Connections {
        target: view.webView.profile
        function onDownloadRequested(download) {
            testCase.downloadCount++
            download.cancel()
        }
    }

    // A PDF link must open in the built-in viewer, not start a download.
    function test_pdfShownInline() {
        view.url = Qt.resolvedUrl("test.pdf")
        tryCompare(view, "title", "PDF test", 20000)
        compare(testCase.downloadCount, 0)
    }
}
