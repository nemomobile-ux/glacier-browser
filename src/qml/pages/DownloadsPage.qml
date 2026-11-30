import QtQuick
import Nemo
import Nemo.Controls

Page {
    id: downloadsPage

    headerTools: HeaderToolsLayout {
        title: qsTr("Downloads")
        showBackButton: true
        tools: [
            ToolButton {
                iconSource: "image://theme/trash"
                visible: downloadsView.count > 0
                onClicked: downloadModel.clearFinished()
            }
        ]
    }

    Connections {
        target: downloadModel
        function onRetryRequested(url) {
            if (typeof tabModel !== "undefined") {
                tabModel.addTab(url)
            }
        }
    }

    ListView {
        id: downloadsView
        anchors.fill: parent
        clip: true
        model: downloadModel

        delegate: ListViewItemWithActions {
            width: (parent != null) ? parent.width : 0
            height: Theme.itemHeightExtraLarge
            label: fileName
            description: {
                var sizeText = ""
                if (totalBytes > 0) {
                    var mb = totalBytes / (1024 * 1024)
                    sizeText = mb >= 1 ? mb.toFixed(1) + " MB" : Math.round(totalBytes / 1024) + " KB"
                }
                if (isFinished && state === 2) return qsTr("Completed") + (sizeText.length > 0 ? " · " + sizeText : "")
                if (isFinished && state === 3) return qsTr("Cancelled")
                if (isFinished && state === 4) return qsTr("Interrupted")
                if (isPaused) return qsTr("Paused") + (totalBytes > 0 ? " · " + Math.round(receivedBytes * 100 / totalBytes) + "%" : "")
                if (totalBytes > 0) return Math.round(receivedBytes * 100 / totalBytes) + "%" + (sizeText.length > 0 ? " · " + sizeText : "")
                return qsTr("Downloading")
            }
            showNext: false
            iconVisible: false

            onClicked: {
                if (isFinished && state === 2) {
                    Qt.openUrlExternally("file://" + downloadDirectory + "/" + fileName)
                }
            }

            actions: [
                ActionButton {
                    iconSource: "image://theme/refresh"
                    visible: isFinished && state !== 2
                    onClicked: downloadModel.retry(index)
                },
                ActionButton {
                    iconSource: "image://theme/folder"
                    visible: isFinished && state === 2
                    onClicked: Qt.openUrlExternally("file://" + downloadDirectory)
                },
                ActionButton {
                    iconSource: isPaused ? "image://theme/play" : "image://theme/pause"
                    visible: !isFinished
                    onClicked: isPaused ? downloadModel.resume(index) : downloadModel.pause(index)
                },
                ActionButton {
                    iconSource: "image://theme/times"
                    onClicked: {
                        if (!isFinished) downloadModel.cancel(index)
                        downloadModel.remove(index)
                    }
                }
            ]
        }

        Label {
            anchors.centerIn: parent
            visible: downloadsView.count === 0
            text: qsTr("No downloads")
            font.pixelSize: Theme.fontSizeLarge
            color: Theme.textColor
        }
    }
}
