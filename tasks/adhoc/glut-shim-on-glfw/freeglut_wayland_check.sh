#!/usr/bin/env bash
#
# Does freeglut 3.8.0's Wayland backend run these demos? Builds freeglut from source with
# FREEGLUT_WAYLAND=ON (through the repository's SB4_FETCH_FREEGLUT option) into
# build/freeglut-wl, starts a headless weston, and runs a few demos against it.
# Run inside the project container: make shell-exec SCRIPT=tasks/adhoc/glut-shim-on-glfw/freeglut_wayland_check.sh
# The compositor and the Wayland development packages are installed into the ephemeral
# container by tasks/adhoc/glut-shim-on-glfw/install_wayland_test_packages.sh, not baked
# into the image.
set -uo pipefail
repo="$(cd "$(dirname "$0")/../../.." && pwd)"
build="$repo/build/freeglut-wl"
bash "$repo/tasks/adhoc/glut-shim-on-glfw/install_wayland_test_packages.sh" || exit 1

status=0
cmake -S "$repo" -B "$build" -DSB4_FETCH_FREEGLUT=ON -DFREEGLUT_WAYLAND=ON >"$build.configure.log" 2>&1 || status=1
tail -3 "$build.configure.log"
for target in chapt01_block chapt05_spot chapt15_shaders; do
    cmake --build "$build" --target "$target" -j"$(nproc)" >"$build.$target.log" 2>&1 \
        || { echo "build $target failed:"; grep -m5 -i error "$build.$target.log"; status=1; }
done

source "$repo/tasks/adhoc/glut-shim-on-glfw/start_headless_weston.sh"
echo "$(weston --version)"
# freeglut's Wayland backend binds wl_shell, which current compositors do not offer.
echo "wl_shell in freeglut's Wayland backend: $(grep -c wl_shell "$build/_deps/freeglut-src/src/wayland/fg_init_wl.c") lines"
for demo in chapt01/block chapt05/spot chapt15/shaders; do
    name="${demo#*/}"
    dir="$build/bin/$demo"
    [ -x "$dir/$name" ] || { echo "$demo: no binary"; continue; }
    (cd "$dir" && timeout 4 "./$name" >"$build.$name.out" 2>&1); code=$?
    echo "$demo: exit $code; $(head -c 300 "$build.$name.out" | tr '\n' ' ')"
done
stop_headless_weston
exit $status
