#!/usr/bin/env bash
set -e
cd /superbible4/

# clangd reads build/cmake-ctr/compile_commands.json (named by the repo's .clangd).
# CMake records absolute paths, so a build dir configured outside this
# container (another mount path) gives clangd paths that do not exist here.
# Configure one for this mount when it is missing, was set up elsewhere, or
# has no database; configuring writes compile_commands.json without compiling.
build_source=$(sed -n 's/^CMAKE_HOME_DIRECTORY:INTERNAL=//p' \
    build/cmake-ctr/CMakeCache.txt 2>/dev/null || true)
if [ "$build_source" != "/superbible4" ] ||
    [ ! -f build/cmake-ctr/compile_commands.json ]; then
    if [ -n "$build_source" ] && [ "$build_source" != "/superbible4" ]; then
        echo "shell.sh: build/cmake-ctr was configured for $build_source;" \
            "reconfiguring it for /superbible4" >&2
        rm -rf build/cmake-ctr
    fi
    cmake -S . -B build/cmake-ctr -DCMAKE_EXPORT_COMPILE_COMMANDS=ON >/dev/null ||
        echo "shell.sh: configuring build/cmake-ctr failed; clangd has no compile database" >&2
fi
# The Python port's virtual environment (ruff, ty, python with every pinned dependency).
# Keep the venv's name out of the prompt (.extrabashrc sets the prompt).
export VIRTUAL_ENV_DISABLE_PROMPT=1
[ -f /venv/bin/activate ] && source /venv/bin/activate
exec bash "$@"
