#!/bin/bash
# Fills a home folder with local web pages and browser settings, then runs the browser with that home folder.
# Usage: ui-steps-home.sh HOME APPLICATION
# The folder is made again at every start, so that tabs, bookmarks and history of the last run do not stay.
# No page needs the network: the tabs open file:// pages; the default search engine and so the new tab go to
# http://localhost, which refuses the connection.
set -e
TEST_HOME=$1
shift

rm -rf "$TEST_HOME"
mkdir -p "$TEST_HOME/pages" "$TEST_HOME/.config/NemoMobile"
PAGES=$TEST_HOME/pages

function page() {
    local file=$1
    local title=$2
    local color=$3
    local body=$4
    printf '<!DOCTYPE html>\n<html><head><meta charset="utf-8"><title>%s</title></head>\n' "$title" > "$PAGES/$file"
    printf '<body style="background:%s;color:#000;font:32px sans-serif"><h1>%s</h1>%s</body></html>\n' \
        "$color" "$title" "$body" >> "$PAGES/$file"
}

page index.html "Start page" "#ffe066" '<p><a href="second.html">Second page</a></p>'
page second.html "Second page" "#8ce99a" '<p>A page reached by a link.</p>'
page third.html "Third page" "#ffffff" '<p>A white page.</p>'
page search.html "Search results" "#a5d8ff" '<p id="query"></p><script>
document.getElementById("query").textContent = new URLSearchParams(location.search).get("q");</script>'
page user-agent.html "User agent" "#ffffff" '<script>document.title = navigator.userAgent;</script>'

# Two tabs, the first one shown; two search engines, the default one on localhost
cat > "$TEST_HOME/.config/NemoMobile/glacier-browser.conf" <<CONF
[General]
currentTabIndex=0
defaultSearchEngine=1
searchEngines="@ByteArray([{\"name\":\"Local pages\",\"urlTemplate\":\"file://$PAGES/search.html?q=%s\",\"keyword\":\"l\"},{\"name\":\"Localhost\",\"urlTemplate\":\"http://localhost/?q=%s\",\"keyword\":\"h\"}])"

[tabs]
1\\url=file://$PAGES/index.html
2\\url=file://$PAGES/third.html
size=2
CONF

export HOME=$TEST_HOME
export XDG_CONFIG_HOME=$TEST_HOME/.config
export XDG_DATA_HOME=$TEST_HOME/.local/share
export XDG_CACHE_HOME=$TEST_HOME/.cache
exec "$@"
