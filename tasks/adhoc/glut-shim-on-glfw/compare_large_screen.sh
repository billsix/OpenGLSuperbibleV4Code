#!/usr/bin/env bash
#
# Rerun tools/run_cmake_demos_xvfb.sh for the freeglut and the shim build on a
# 1280x1024 screen, which every demo window fits, and compare the two captures of
# each demo with ImageMagick (absolute error, pixels): build/compare-large.tsv. The
# 800x600 tables are kept as build/<dir>-800-run.tsv.
#   make shell-exec SCRIPT=tasks/adhoc/glut-shim-on-glfw/compare_large_screen.sh
set -uo pipefail
repo="$(cd "$(dirname "$0")/../../.." && pwd)"
cd "$repo/build" || exit 1
for dir in cmake-ctr cmake-ctr-glfw; do
    [ -f "$dir-800-run.tsv" ] || cp "$dir-run.tsv" "$dir-800-run.tsv"
    rm -rf "$dir-shots"
    SCREEN=1280x1024 BUILD_DIR="$dir" bash "$repo/tools/run_cmake_demos_xvfb.sh" | tail -1
done
printf 'demo\tfreeglut_vs_shim\n' >compare-large.tsv
for shot in cmake-ctr-shots/*.png; do
    name="$(basename "$shot" .png)"
    pixels=$(compare -metric AE "$shot" "cmake-ctr-glfw-shots/$name.png" null: 2>&1 | cut -d' ' -f1)
    printf '%s\t%s\n' "$name" "$pixels" >>compare-large.tsv
done
echo "compare table: build/compare-large.tsv"
