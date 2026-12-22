#!/usr/bin/env bash
#
# Run one shim demo on a headless weston under gdb and print the backtrace of a crash.
#   make shell-exec CMD='bash tasks/adhoc/glut-shim-on-glfw/debug_wayland_demo.sh chapt01/block'
set -uo pipefail
repo="$(cd "$(dirname "$0")/../../.." && pwd)"
demo="${1:?usage: debug_wayland_demo.sh <chapter>/<demo>}"
bash "$repo/tasks/adhoc/glut-shim-on-glfw/install_wayland_test_packages.sh" || exit 1
source "$repo/tasks/adhoc/glut-shim-on-glfw/start_headless_weston.sh"
cd "$repo/build/${BUILD_DIR:-cmake-ctr-glfw}/bin/$demo" || exit 1
timeout 20 gdb -q -batch -ex run -ex bt -ex 'info threads' "./${demo#*/}" 2>&1 | grep -v "^\[New Thread\|^\[Thread" | tail -40
stop_headless_weston
