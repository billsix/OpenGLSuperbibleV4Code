#!/usr/bin/env bash
# Capture every demo of the port, run inside the container:  capture_all.sh OUT_DIR [FRAMES] [PART_OF_PATH]
# Writes OUT_DIR/<chapter>-<demo>.txt, one per demo. Needs Mesa and Xvfb (both in the image).
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repo="${REPO:-$(cd "$here/../../.." && pwd)}"
out="$1"; frames="${2:-45}"; only="${3:-}"
mkdir -p "$out"
export LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 DISPLAY=:97 PYTHONDONTWRITEBYTECODE=1
unset WAYLAND_DISPLAY
Xvfb :97 -screen 0 800x600x24 +extension GLX >/dev/null 2>&1 &
xvfb=$!
sleep 1
run() {
    name="$(echo "${1#"$2"/python/}" | cut -d/ -f1,2 | tr / -)"
    timeout -s KILL "${SECS:-50}" python "$3/capture_frames.py" "$1" "$5" >"$4/$name.txt" 2>"$4/$name.err"
    echo "exit=$?" >>"$4/$name.err"
}
export -f run
find "$repo/python" -mindepth 3 -path "*${only}*" -name '*.py' | sort |
    xargs -P 10 -I{} bash -c 'run "$@"' _ {} "$repo" "$here" "$out" "$frames"
kill "$xvfb"
echo "$(grep -lx end "$out"/*.txt | wc -l) of $(ls "$out"/*.txt | wc -l) demos reached the last frame"
