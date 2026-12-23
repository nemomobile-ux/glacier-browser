import QtQml

QtObject {
    property string serviceName
    property string identity
    property string desktopEntry
    property bool canControl
    property bool canRaise
    property bool canQuit
    property bool canPlay
    property bool canPause
    property bool canGoNext
    property bool canGoPrevious
    property bool canSeek
    property bool hasTrackList
    property bool hasLoopStatus
    property bool hasShuffle
    property int playbackStatus
    property MprisMetaData metaData: MprisMetaData {}

    signal raiseRequested()
    signal quitRequested()
    signal playRequested()
    signal pauseRequested()
    signal playPauseRequested()
    signal stopRequested()
}
