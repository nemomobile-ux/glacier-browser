#!/bin/bash
# A second start with a link opens it in the running browser (libglacierapp 1.2.14 gives it the arguments).
# Run it in a session bus of its own: dbus-run-session -- second-start.sh HOME APPLICATION
# The first start runs the steps of GLACIER_TEST_STEPS in the home folder of ui-steps-home.sh; the steps wait for the
# page of the second start. The second start must not load its own window: it exits.
TEST_HOME=$1
APP=$2
SERVICE=org.glacier.glacier_browser
HERE=$(dirname "$0")

"$HERE/ui-steps-home.sh" "$TEST_HOME" "$APP" &
FIRST=$!

# The browser object is registered after the window is loaded
for i in $(seq 300); do
    if dbus-send --session --print-reply --dest=$SERVICE / org.freedesktop.DBus.Introspectable.Introspect 2> /dev/null \
        | grep -q org.glacier.browser; then
        break
    fi
    sleep 0.1
done

if ! GLACIER_TEST_STEPS= HOME=$TEST_HOME XDG_CONFIG_HOME=$TEST_HOME/.config XDG_DATA_HOME=$TEST_HOME/.local/share \
    XDG_CACHE_HOME=$TEST_HOME/.cache timeout 30 "$APP" "file://$TEST_HOME/pages/second.html"; then
    echo "FAIL: the second start did not exit with 0"
    kill $FIRST
    exit 1
fi

# The steps of the first start pass when it opened the link
wait $FIRST
