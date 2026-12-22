#!/usr/bin/env bash
#
# Drive the GLUT shim's menus under Xvfb with xdotool and capture each step:
# chapt03/star (a menu of two sub-menus) and chapt14/shadowmap (entries relabelled by
# glutChangeToMenuEntry inside the menu callback). Offsets are pixels from the point
# that was right-clicked, where the pop-up's top left corner opens. Writes
# build/menu-check/<demo>-<step>.png. Run inside the project container after
# tasks/adhoc/glut-shim-on-glfw/build_and_run_both.sh:
#   make shell-exec SCRIPT=tasks/adhoc/glut-shim-on-glfw/menu_check.sh
set -uo pipefail
repo="$(cd "$(dirname "$0")/../../.." && pwd)"
bin="$repo/build/${BUILD_DIR:-cmake-ctr-glfw}/bin"
shots="$repo/build/menu-check"
mkdir -p "$shots"
export LIBGL_ALWAYS_SOFTWARE=1 DISPLAY=:98 SB4_GLFW_PLATFORM=x11
unset WAYLAND_DISPLAY XDG_SESSION_TYPE
Xvfb :98 -screen 0 800x600x24 +extension GLX >/dev/null 2>&1 &
xvfb=$!
sleep 2
openbox >/dev/null 2>&1 &
wm=$!
sleep 1

# start <chapter>/<demo>: runs the demo and sets cx, cy to its window's centre.
start() {
    local dir="$bin/$1"
    (cd "$dir" && exec "./${1#*/}" >"$shots/${1#*/}.out" 2>&1) &
    demo_pid=$!
    sleep 2
    local window
    window=$(xdotool search --pid "$demo_pid" 2>/dev/null | tail -1)
    eval "$(xdotool getwindowgeometry --shell "$window")"
    cx=$((X + WIDTH / 2))
    cy=$((Y + HEIGHT / 2))
}

shot() {
    sleep 0.6
    import -window root "$shots/$1.png"
}

start chapt03/star
xdotool mousemove "$cx" "$cy" click 3
shot star-1-menu-open
xdotool mousemove $((cx + 20)) $((cy + 12))
shot star-2-mode-submenu
# The window is too narrow for the sub-menu on the right, so ImGui opens it on the left.
xdotool mousemove $((cx - 30)) $((cy + 12))
sleep 0.3
xdotool mousemove $((cx - 40)) $((cy + 30)) click 1
shot star-3-outline-chosen
kill "$demo_pid"

start chapt14/shadowmap
xdotool mousemove "$cx" "$cy" click 3
shot shadowmap-1-menu-open
xdotool mousemove $((cx + 30)) $((cy + 12)) click 1
shot shadowmap-2-shadows-toggled
xdotool mousemove "$cx" "$cy" click 3
shot shadowmap-3-menu-relabelled
xdotool key Escape
shot shadowmap-4-escape-closed
kill "$demo_pid"

kill "$wm" "$xvfb" 2>/dev/null
echo "menu check: $(ls "$shots"/*.png | wc -l) captures in build/menu-check"
