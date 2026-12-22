#!/usr/bin/env bash
#
# Build and run one C++ demo: tools/run_c_demo.sh chapt01/block
# GLUT=freeglut (the default) builds into build/cmake-ctr and runs on X11 (or XWayland) with WAYLAND_DISPLAY and
# XDG_SESSION_TYPE unset: the system freeglut is an X11 build. GLUT=glfw builds with the GLUT shim on GLFW
# (SB4_GLUT=glfw) into build/cmake-ctr-glfw and keeps the environment, so GLFW opens a native Wayland window on a
# Wayland session. Both trees are container-only (a host build in build/cmake has a different CMake cache). Builds
# only that demo's CMake target, then runs it from its own directory. Run inside the container
# (make run-c DEMO=chapt01/block [GLUT=glfw]).
set -uo pipefail
repo="$(cd "$(dirname "$0")/.." && pwd)"
demo="${1:?usage: run_c_demo.sh <chapter>/<demo>, e.g. chapt01/block}"
chapter="${demo%%/*}"
name="${demo#*/}"
glut="${GLUT:-freeglut}"
case "$glut" in
    freeglut) build="$repo/build/cmake-ctr" ;;
    glfw) build="$repo/build/cmake-ctr-glfw" ;;
    *)
        echo "run_c_demo.sh: GLUT=$glut: expected freeglut or glfw" >&2
        exit 2
        ;;
esac
cmake -S "$repo" -B "$build" -DSB4_GLUT="$glut" >/dev/null || exit 1
cmake --build "$build" --target "${chapter}_${name}" -j"$(nproc)" || exit 1
cd "$build/bin/$chapter/$name" || exit 1
if [ "$glut" = glfw ]; then
    exec "./$name"
fi
exec env -u WAYLAND_DISPLAY -u XDG_SESSION_TYPE "./$name"
