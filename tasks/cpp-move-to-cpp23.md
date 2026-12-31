# Build the C++ as C++23

**Status:** blocked

**Blocked on:** the Windows build being confirmed at C++17, as macOS was on 2026-12-31
(`tasks/cmake-verify-macos-windows.md`)

**Recheck:** `test ! -e tasks/cmake-verify-macos-windows.md` succeeds once that task is
archived.

**Priority:** 9

**Difficulty:** 2

## BLUF

`CMakeLists.txt` pins C++17; the maintainer's C++ standard uses C++23. Raising it is one
line and a look at the compilers on macOS and Windows, which nobody has run yet. Done
means C++23 in `CMakeLists.txt` and a build on all three systems.

## Context

The pin was set on 2026-12-31 for `examples/src/shared/gl_state.h`. Fedora's g++ and
Clang both build C++23. Asked for by William Emerison Six <billsix@gmail.com>,
2026-12-31, as part of the modernization.
