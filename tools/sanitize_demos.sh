#!/usr/bin/env bash
#
# Build the C++ demos with AddressSanitizer and UndefinedBehaviorSanitizer (Clang) and run them, with the input that
# probe_demo_frames.sh gives them. Prints each distinct report and fails when there is one. Runs from anywhere:
#   bash tools/sanitize_demos.sh [chapter/demo ...]
# SANITIZE_BUILD (default build/sanitize) is the build directory; PROBE_SECONDS (default 45) limits each demo.
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.." || exit 1
build="${SANITIZE_BUILD:-build/sanitize}"
flags="-fsanitize=address,undefined -fno-omit-frame-pointer"
cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
    -DCMAKE_C_FLAGS="$flags" -DCMAKE_CXX_FLAGS="$flags" >/dev/null || exit 1
cmake --build "$build" -- -k 0 >"$build/build.log" 2>&1 || { grep -A6 "error:" "$build/build.log"; exit 1; }
logs="$(realpath "$build")/logs"
rm -rf "$logs"
mkdir -p "$logs"
# Leaks are not checked: a demo ends with exit(), and the OpenGL driver keeps memory of its own.
export ASAN_OPTIONS="detect_leaks=0:log_path=$logs/report" UBSAN_OPTIONS="print_stacktrace=1:log_path=$logs/report"
bash tools/probe_demo_frames.sh "$build" "$logs" "$@"
# A demo that drew nothing was not checked. GLXBasics runs, but has no GLUT for the probe to record.
status=0
for log in "$logs"/*.log; do
    [ "$(basename "$log")" = chapt21-GLXBasics.log ] && continue
    [ "$(wc -l <"$log")" -gt 1 ] || { echo "drew no frame: $(basename "$log" .log)"; status=1; }
done
if compgen -G "$logs/report.*" >/dev/null; then
    # The line that names a defect: "file.cpp:12:3: runtime error: ..." or "ERROR: AddressSanitizer: ...", and the
    # first frame of an AddressSanitizer report that is in this repository's own code.
    grep -hE "runtime error:|ERROR: AddressSanitizer|#[0-9]+ .*/examples/src/" "$logs"/report.* | sed -E 's/^==[0-9]+==//; s/0x[0-9a-f]+/0x/g' | sort | uniq -c | sort -rn | head -40
    status=1
fi
[ "$status" -eq 0 ] && echo "sanitize: $(find "$logs" -name '*.log' | wc -l) demos, no report"
exit "$status"
