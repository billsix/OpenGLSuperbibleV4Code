#!/usr/bin/env bash
#
# Start every demo built by the CMake build (build/cmake/bin/<chapter>/<demo>/) under Xvfb with Mesa's software renderer, let it run a few
# seconds, capture the screen, and record whether it stayed alive and drew something. Run inside the container
# after `cmake --build build/cmake` (BUILD_DIR=cmake-ctr for another build dir under build/):   make shell-exec SCRIPT=tools/run_cmake_demos_xvfb.sh
# Writes build/<BUILD_DIR>-run.tsv and build/<BUILD_DIR>-shots/ (build/cmake-run.tsv and build/cmake-shots/ by default): chapter,
# demo, result (alive/exited/crashed/no-binary), exit code, distinct colours in the capture, stderr first line. "alive" = still
# running when the timeout fired. A build with SB4_GLUT=glfw (the GLUT shim) runs on X11 here too. SCREEN=1280x1024 sets the
# Xvfb screen (default 800x600, which the many 800x600 and larger demo windows overfill: freeglut's window then runs
# past the screen edge, and the shim's is fitted to the screen, so the two captures differ).
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repo="$(cd "$here/.." && pwd)"
scratch="$repo/build"
secs="${SECS:-5}"
export LIBGL_ALWAYS_SOFTWARE=1
export DISPLAY=:99
# Keep every demo on Xvfb. With XDG_SESSION_TYPE=wayland (the Makefile passes it) GLFW tries Wayland first, and
# libwayland's default socket, wayland-0 in XDG_RUNTIME_DIR, can be a real desktop's compositor: so the shim build
# is told to use X11, and the Wayland variables are dropped.
unset WAYLAND_DISPLAY XDG_SESSION_TYPE
export SB4_GLFW_PLATFORM=x11
build_dir="${BUILD_DIR:-cmake}"
shots="$repo/build/$build_dir-shots"
Xvfb :99 -screen 0 "${SCREEN:-800x600}x24" +extension GLX >/dev/null 2>&1 &
xvfb=$!
sleep 2
# A window manager: freeglut's glutSetWindowTitle asks the X server for EWMH atoms and dies with BadAtom
# without one.
if [ "${WM:-1}" = 1 ] && command -v openbox >/dev/null; then openbox >/dev/null 2>&1 & wm=$!; sleep 1; fi
mkdir -p "$shots"
out="$repo/build/$build_dir-run.tsv"
printf 'chapter\tdemo\tresult\texit\tcolours\tstderr\n' > "$out"
cd "$scratch/$build_dir/bin" || exit 1
for dir in $(find chapt* -mindepth 1 -maxdepth 1 -type d | sort); do
    chapter="${dir%%/*}"; demo="${dir#*/}"
    prog=""
    for candidate in $(find "$dir" -maxdepth 1 -type f -executable ! -name '*.o'); do
        if file -b "$candidate" | grep -q '^ELF'; then prog="$candidate"; break; fi
    done
    if [ -z "$prog" ]; then
        printf '%s\t%s\tno-binary\t-\t-\t\n' "$chapter" "$demo" >> "$out"
        continue
    fi
    (cd "$dir" && timeout "$secs" "./$(basename "$prog")" >/dev/null 2>"$scratch/cmake-err.txt") &
    pid=$!
    sleep $(( secs - 2 ))
    import -window root "$shots/$chapter-$demo.png" 2>/dev/null
    wait "$pid"; code=$?
    colours=$(identify -format %k "$shots/$chapter-$demo.png" 2>/dev/null || echo 0)
    case "$code" in
        124) result=alive ;;
        0) result=exited ;;
        *) result=crashed ;;
    esac
    err=$(head -1 "$scratch/cmake-err.txt" | tr '\t' ' ' | cut -c1-160)
    printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$chapter" "$demo" "$result" "$code" "$colours" "$err" >> "$out"
done
kill "${wm:-0}" "$xvfb" 2>/dev/null
echo "run table: $(grep -c $'\talive\t' "$out") alive of $(($(wc -l < "$out") - 1))"
