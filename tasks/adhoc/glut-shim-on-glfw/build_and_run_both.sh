#!/usr/bin/env bash
#
# Build every demo twice, with the system freeglut (build/cmake-ctr) and with the GLUT
# shim on GLFW (build/cmake-ctr-glfw), then run each tree under Xvfb with
# tools/run_cmake_demos_xvfb.sh. Run inside the project container:
#   make shell-exec SCRIPT=tasks/adhoc/glut-shim-on-glfw/build_and_run_both.sh
# Every step runs; the exit status is non-zero if any failed.
set -uo pipefail
repo="$(cd "$(dirname "$0")/../../.." && pwd)"
status=0
for glut in freeglut glfw; do
    case "$glut" in
        freeglut) dir=cmake-ctr ;;
        glfw) dir=cmake-ctr-glfw ;;
        *) exit 2 ;;
    esac
    log="$repo/build/$dir-build.log"
    mkdir -p "$repo/build"
    { cmake -S "$repo" -B "$repo/build/$dir" -DSB4_GLUT="$glut" \
        && cmake --build "$repo/build/$dir" -j"$(nproc)" -- -k; } >"$log" 2>&1 || status=1
    echo "$glut build: $(grep -c 'Error [0-9]' "$log") make errors; log build/$dir-build.log"
    BUILD_DIR="$dir" "$repo/tools/run_cmake_demos_xvfb.sh" || status=1
done
exit $status
