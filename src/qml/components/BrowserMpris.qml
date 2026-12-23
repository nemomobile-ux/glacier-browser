import QtQuick
import Amber.Mpris 1.0

Item {
    id: root

    property var browserWindow: null
    property var activeWebView: null
    property bool mediaPlaying: false
    property bool hasActiveMedia: (activeWebView !== null
                                   && typeof activeWebView.recentlyAudible !== "undefined"
                                   && activeWebView.recentlyAudible) || mediaPlaying

    Timer {
        interval: 3000
        repeat: true
        running: activeWebView !== null
        triggeredOnStart: true
        onTriggered: root.refreshMediaState()
    }

    Connections {
        target: activeWebView
        function onUrlChanged() { root.refreshMediaState() }
    }

    MprisPlayer {
        id: player

        serviceName: "glacier-browser"
        identity: qsTr("Browser")
        desktopEntry: "glacier-browser"
        canControl: true
        canRaise: true
        canQuit: true
        canPlay: root.hasActiveMedia
        canPause: root.hasActiveMedia
        canGoNext: false
        canGoPrevious: false
        canSeek: false
        hasTrackList: false
        hasLoopStatus: false
        hasShuffle: false
        playbackStatus: root.hasActiveMedia ? Mpris.Playing : Mpris.Stopped
        // A D-Bus object path, so the URL goes in as a hex hash; MPRIS has NoTrack for no track
        metaData.trackId: activeWebView ? "/org/glacier/browser/track/" + Qt.md5(activeWebView.url.toString())
                                        : "/org/mpris/MediaPlayer2/TrackList/NoTrack"
        metaData.title: activeWebView ? activeWebView.title : ""
        metaData.url: activeWebView ? activeWebView.url.toString() : ""

        onRaiseRequested: {
            if (browserWindow) {
                browserWindow.raise()
                browserWindow.requestActivate()
            }
        }

        onQuitRequested: Qt.quit()

        onPlayRequested: root.mediaCommand("play")
        onPauseRequested: root.mediaCommand("pause")
        onPlayPauseRequested: root.mediaCommand("playPause")
        onStopRequested: root.mediaCommand("stop")
    }

    function refreshMediaState() {
        if (!activeWebView) {
            mediaPlaying = false
            return
        }
        if (typeof activeWebView.recentlyAudible !== "undefined" && activeWebView.recentlyAudible) {
            mediaPlaying = true
            return
        }
        try {
            activeWebView.runJavaScript(
                "(function(){var els=document.querySelectorAll('video,audio'); for(var i=0;i<els.length;i++){if(!els[i].paused && !els[i].ended && els[i].readyState>2) return true;} return false;})()",
                function(result) { root.mediaPlaying = result === true }
            )
        } catch (e) {
            mediaPlaying = false
        }
    }

    function mediaCommand(cmd) {
        if (!activeWebView) return
        var js = ""
        if (cmd === "play") {
            js = "(function(){var es=document.querySelectorAll('video,audio'); for(var i=0;i<es.length;i++){if(es[i].paused){es[i].play(); break;}}})()"
        } else if (cmd === "pause") {
            js = "(function(){var es=document.querySelectorAll('video,audio'); for(var i=0;i<es.length;i++){if(!es[i].paused){es[i].pause();}}})()"
        } else if (cmd === "playPause") {
            js = "(function(){var es=document.querySelectorAll('video,audio'); for(var i=0;i<es.length;i++){if(es[i].paused){es[i].play();} else {es[i].pause();} break;}})()"
        } else if (cmd === "stop") {
            js = "(function(){var es=document.querySelectorAll('video,audio'); for(var i=0;i<es.length;i++){es[i].pause(); es[i].currentTime=0;}})()"
        }
        if (js.length > 0) {
            try { activeWebView.runJavaScript(js) } catch (e) {}
        }
    }
}
