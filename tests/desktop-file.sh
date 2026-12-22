#!/bin/bash
# The desktop file must make the browser the handler of web links: xdg-desktop-portal and GIO pick the application by
# MimeType and pass the link through %u or %U in Exec. Without them Qt.openUrlExternally("https://...") opens nothing.
# Usage: desktop-file.sh DESKTOP_FILE
FILE=$1
FAILED=0

function check() {
    local name=$1
    local pattern=$2
    if grep -q -E "$pattern" "$FILE"; then
        echo "PASS  $name"
    else
        echo "FAIL  $name"
        FAILED=1
    fi
}

check "Exec passes the URL" '^Exec=.* %[uU]$'
check "handles http links" '^MimeType=(.*;)?x-scheme-handler/http;'
check "handles https links" '^MimeType=(.*;)?x-scheme-handler/https;'
check "handles HTML files" '^MimeType=(.*;)?text/html;'
# GIO gives the activation token of a link (XDG_ACTIVATION_TOKEN) only to an app with StartupNotify; the running
# browser needs it to come to the front
check "gets the activation token" '^StartupNotify=true$'
exit $FAILED
