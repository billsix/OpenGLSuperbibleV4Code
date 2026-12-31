#!/usr/bin/env bash
#
# Check the first-party C++ that CMake builds: Clang's warnings as errors (SB4_LINT in examples/CMakeLists.txt), then
# clang-tidy with .clang-tidy. Both run, and either one failing fails the script. Runs from anywhere:
#   bash tools/lint_cpp.sh [build directory]
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.." || exit 1
build="${1:-build/lint}"
cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DSB4_LINT=ON >/dev/null || exit 1
status=0
cmake --build "$build" -- -k 0 >"$build/warnings.log" 2>&1 || { grep -A6 "error:" "$build/warnings.log"; status=1; }
# The sources CMake compiles, less the vendored ones and the thunderbird's tables of numbers.
python3 - "$build/compile_commands.json" <<'PY' | xargs -P "$(nproc)" -n 4 clang-tidy -p "$build" --quiet 2>/dev/null || status=1
import json
import sys

for entry in json.load(open(sys.argv[1])):
    name = entry["file"]
    if "/examples/src/" in name and name.endswith(".cpp") and not name.endswith(("body.cpp", "glass.cpp")):
        print(name)
PY
[ "$status" -eq 0 ] && echo "lint: clean"
exit "$status"
