#!/usr/bin/env bash
#
# Compile every C++ demo twice: with the system freeglut and with the GLUT shim on GLFW. Both builds run, and either
# one failing fails the script. Runs from anywhere:
#   bash tools/build_c_demos.sh
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.." || exit 1
status=0
for glut in freeglut glfw; do
    build="build/ci-$glut"
    if cmake -S . -B "$build" -G Ninja -DSB4_GLUT="$glut" >/dev/null &&
        cmake --build "$build" -- -k 0 >"$build/build.log" 2>&1; then
        echo "$glut: $(find "$build/bin" -type f -executable -path '*/chapt*' ! -name '*.*' | wc -l) demos"
    else
        grep -A6 -E "error:|FAILED:" "$build/build.log"
        echo "$glut: the build failed"
        status=1
    fi
done
exit "$status"
