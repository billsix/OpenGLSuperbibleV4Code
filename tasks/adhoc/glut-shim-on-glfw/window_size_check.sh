#!/usr/bin/env bash
#
# Check whether the freeglut/shim pixel differences in static scenes come from the
# 800x600 Xvfb screen: start a few demos in both builds on a 1280x1024 screen,
# print each window's client size (xdotool) and compare the two captures of the
# demo's own window with ImageMagick (absolute error, pixels).
#   make shell-exec SCRIPT=tasks/adhoc/glut-shim-on-glfw/window_size_check.sh
set -uo pipefail
repo="$(cd "$(dirname "$0")/../../.." && pwd)"
shots="$repo/build/window-size-check"
mkdir -p "$shots"
export LIBGL_ALWAYS_SOFTWARE=1 DISPLAY=:96 SB4_GLFW_PLATFORM=x11
unset WAYLAND_DISPLAY XDG_SESSION_TYPE
Xvfb :96 -screen 0 1280x1024x24 +extension GLX >/dev/null 2>&1 &
xvfb=$!
sleep 2
openbox >/dev/null 2>&1 &
wm=$!
sleep 1
for demo in chapt01/block chapt05/ambient chapt14/shadowmap chapt17/proctex chapt16/vertexshaders; do
    name="${demo/\//-}"
    for build in cmake-ctr cmake-ctr-glfw; do
        dir="$repo/build/$build/bin/$demo"
        (cd "$dir" && exec timeout 6 "./${demo#*/}" >/dev/null 2>&1) &
        pid=$!
        sleep 3
        # freeglut sets no _NET_WM_PID, so take the one visible named window.
        window=$(xdotool search --onlyvisible --name '.' 2>/dev/null | tail -1)
        if [ -z "$window" ]; then
            echo "$name $build: no window"
            wait "$pid"
            continue
        fi
        size=$(xdotool getwindowgeometry "$window" | awk '/Geometry:/ {print $2}')
        import -window "$window" "$shots/$name-$build.png"
        echo "$name $build client=$size"
        wait "$pid"
    done
    diff_pixels=$(compare -metric AE "$shots/$name-cmake-ctr.png" "$shots/$name-cmake-ctr-glfw.png" null: 2>&1)
    echo "$name freeglut-vs-shim AE=$diff_pixels"
done
kill "$wm" "$xvfb" 2>/dev/null
