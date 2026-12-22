#!/usr/bin/env bash
#
# Start every demo built with the GLUT shim (SB4_GLUT=glfw, build/<BUILD_DIR>, default
# cmake-ctr-glfw) on weston with Mesa's software renderer, the Wayland counterpart of
# tools/run_cmake_demos_xvfb.sh. GLFW picks its Wayland backend from WAYLAND_DISPLAY.
# WESTON_BACKEND=x11 (the default here) runs weston on a private Xvfb and captures that
# screen; WESTON_BACKEND=headless captures with weston-screenshooter (GLFW 3.4 crashes
# there: the headless backend has no seat). Writes build/<BUILD_DIR>-wayland-run.tsv and
# build/<BUILD_DIR>-wayland-shots/, in the same columns as the Xvfb table. Run inside the project container:
#   make shell-exec SCRIPT=tasks/adhoc/glut-shim-on-glfw/run_demos_wayland.sh
set -uo pipefail
repo="$(cd "$(dirname "$0")/../../.." && pwd)"
build_dir="${BUILD_DIR:-cmake-ctr-glfw}"
secs="${SECS:-5}"
shots="$repo/build/$build_dir-wayland-shots"
out="$repo/build/$build_dir-wayland-run.tsv"
err="$repo/build/wayland-err.txt"
export WESTON_BACKEND="${WESTON_BACKEND:-x11}"
bash "$repo/tasks/adhoc/glut-shim-on-glfw/install_wayland_test_packages.sh" || exit 1
source "$repo/tasks/adhoc/glut-shim-on-glfw/start_headless_weston.sh"
mkdir -p "$shots"
printf 'chapter\tdemo\tresult\texit\tcolours\tstderr\n' >"$out"
cd "$repo/build/$build_dir/bin" || exit 1
for dir in $(find chapt* -mindepth 1 -maxdepth 1 -type d | sort); do
    chapter="${dir%%/*}"
    demo="${dir#*/}"
    prog="$dir/$demo"
    if [ ! -x "$prog" ]; then
        printf '%s\t%s\tno-binary\t-\t-\t\n' "$chapter" "$demo" >>"$out"
        continue
    fi
    (cd "$dir" && timeout "$secs" "./$demo" >/dev/null 2>"$err") &
    pid=$!
    sleep $((secs - 2))
    if [ "$WESTON_BACKEND" = x11 ]; then
        DISPLAY=:97 import -window root "$shots/$chapter-$demo.png" 2>/dev/null
    else
        rm -f "$shots"/wayland-screenshot*.png
        (cd "$shots" && timeout 5 weston-screenshooter >/dev/null 2>&1)
        shot=$(ls "$shots"/wayland-screenshot*.png 2>/dev/null | head -1)
        [ -n "$shot" ] && mv "$shot" "$shots/$chapter-$demo.png"
    fi
    colours=$(identify -format %k "$shots/$chapter-$demo.png" 2>/dev/null || echo 0)
    wait "$pid"
    code=$?
    case "$code" in
        124) result=alive ;;
        0) result=exited ;;
        *) result=crashed ;;
    esac
    first_error=$(head -1 "$err" | tr '\t' ' ' | cut -c1-160)
    printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$chapter" "$demo" "$result" "$code" "$colours" "$first_error" >>"$out"
done
stop_headless_weston
echo "wayland run table: $(grep -c $'\talive\t' "$out") alive of $(($(wc -l <"$out") - 1))"
