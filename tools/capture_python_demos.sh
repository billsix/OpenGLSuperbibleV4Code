#!/usr/bin/env bash
# Record what every demo of the Python port draws, to compare before and after a change. Inside the container:
#     tools/capture_python_demos.sh OUT_DIR [FRAMES] [PART_OF_PATH]
# Writes OUT_DIR/<chapter>-<demo>.txt with one line a frame (capture_python_frames.py says what is in it). Two runs of
# the same code give the same files, so `diff -r BEFORE AFTER` is the comparison; it covers the scripted keys, not the
# mouse. REPO=/path captures another copy of the tree. About a minute for all of them.
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repo="${REPO:-$(cd "$here/.." && pwd)}"
out="$1"; frames="${2:-45}"; only="${3:-}"
mkdir -p "$out"
export LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 DISPLAY=:97 PYTHONDONTWRITEBYTECODE=1
unset WAYLAND_DISPLAY
Xvfb :97 -screen 0 800x600x24 +extension GLX >/dev/null 2>&1 &
xvfb=$!
sleep 1
run() {
    name="$(echo "${1#"$2"/python/}" | cut -d/ -f1,2 | tr / -)"
    timeout -s KILL "${SECS:-50}" python "$3/capture_python_frames.py" "$1" "$5" >"$4/$name.txt" 2>"$4/$name.err"
    echo "exit=$?" >>"$4/$name.err"
}
export -f run
find "$repo/python" -mindepth 3 -path "*${only}*" -name '*.py' | sort |
    xargs -P 10 -I{} bash -c 'run "$@"' _ {} "$repo" "$here" "$out" "$frames"
kill "$xvfb"
echo "$(grep -lx end "$out"/*.txt | wc -l) of $(ls "$out"/*.txt | wc -l) demos reached the last frame"
