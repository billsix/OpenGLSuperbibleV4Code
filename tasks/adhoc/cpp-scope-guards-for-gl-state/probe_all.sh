#!/usr/bin/env bash
#
# Run every demo of a CMake build under frame_probe, one log a demo: probe_all.sh <build directory> <log directory>
# [chapter/demo ...]. Compare two builds with `diff -rq <logs of one> <logs of the other>`.
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
build="$(realpath "$1")"
mkdir -p "$2"
logs="$(realpath "$2")"
shift 2
g++ -std=c++20 -Wall -O2 -shared -fPIC -o "$logs/frame_probe.so" "$here/frame_probe.cpp" -lGL -lglut -ldl || exit 1
export logs build
display=":$((RANDOM % 500 + 100))"
export DISPLAY="$display" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=1
unset WAYLAND_DISPLAY XDG_SESSION_TYPE
Xvfb "$display" -screen 0 1600x1200x24 +extension GLX >/dev/null 2>&1 &
xvfb=$!
sleep 1
openbox >/dev/null 2>&1 &
wm=$!
sleep 1
probe() {
    demo="$1"
    cd "$build/bin/$demo" || return
    LD_PRELOAD="$logs/frame_probe.so" timeout "${PROBE_SECONDS:-45}" "./${demo#*/}" >"$logs/${demo//\//-}.log" 2>/dev/null
    echo "exit $?" >>"$logs/${demo//\//-}.log"
}
export -f probe
if [ $# -eq 0 ]; then
    mapfile -t demos < <(cd "$build/bin" && find chapt* -mindepth 1 -maxdepth 1 -type d | sort)
    set -- "${demos[@]}"
fi
printf '%s\n' "$@" | xargs -P 10 -I{} bash -c 'probe {}'
kill "$wm" "$xvfb"
