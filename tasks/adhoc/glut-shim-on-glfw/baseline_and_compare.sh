#!/usr/bin/env bash
#
# The GLee baseline and the screenshot comparison. Builds the master branch's tree (GLee
# and the system freeglut), exported beforehand into build/master-src with
#   git archive master | tar -x -C build/master-src
# into build/master-src/build/cmake-ctr, runs it under Xvfb with the current
# tools/run_cmake_demos_xvfb.sh, then compares each demo's capture across the three runs
# (GLee + freeglut, glad + freeglut, glad + the GLUT shim) with ImageMagick: the number
# of differing pixels, writing build/compare.tsv. Animated demos differ by timing alone.
# Run inside the project container:
#   make shell-exec SCRIPT=tasks/adhoc/glut-shim-on-glfw/baseline_and_compare.sh
set -uo pipefail
repo="$(cd "$(dirname "$0")/../../.." && pwd)"
master="$repo/build/master-src"
status=0
if [ "${SKIP_BASELINE:-0}" != 1 ]; then
    { cmake -S "$master" -B "$master/build/cmake-ctr" \
        && cmake --build "$master/build/cmake-ctr" -j"$(nproc)" -- -k; } >"$repo/build/master-build.log" 2>&1 || status=1
    echo "GLee baseline build: $(grep -c 'Error [0-9]' "$repo/build/master-build.log") make errors"
    # run_cmake_demos_xvfb.sh reads build/<BUILD_DIR> beside itself, so run the current
    # copy with the master tree's binaries linked in as build/master.
    ln -sfn "$master/build/cmake-ctr" "$repo/build/master"
    BUILD_DIR=master "$repo/tools/run_cmake_demos_xvfb.sh" || status=1
fi
out="$repo/build/compare.tsv"
printf 'chapter-demo\tglee_vs_glad_freeglut\tglad_freeglut_vs_glad_shim\n' >"$out"
for shot in "$repo"/build/master-shots/*.png; do
    name="$(basename "$shot" .png)"
    glad="$repo/build/cmake-ctr-shots/$name.png"
    shim="$repo/build/cmake-ctr-glfw-shots/$name.png"
    a=$(compare -metric AE "$shot" "$glad" null: 2>&1 | cut -d' ' -f1)
    b=$(compare -metric AE "$glad" "$shim" null: 2>&1 | cut -d' ' -f1)
    printf '%s\t%s\t%s\n' "$name" "${a:-missing}" "${b:-missing}" >>"$out"
done
echo "compare table: build/compare.tsv"
exit $status
