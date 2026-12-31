# Build the C++ as C++23

**Status:** ready, not started. What it waited for, the macOS and Windows builds at
C++17, was confirmed on 2026-12-31 (`tasks/cmake-verify-macos-windows.md`). The
maintainer builds on both again after the change.

**Priority:** 9

**Difficulty:** 2

## BLUF

`CMakeLists.txt` pins C++17; the maintainer's C++ standard uses C++23. Raising it is one
line and a look at the compilers on macOS and Windows, which build it at C++17. Done
means C++23 in `CMakeLists.txt` and a build on all three systems.

## Context

The pin was set on 2026-12-31 for `examples/src/shared/gl_state.h`. Fedora's g++ and
Clang both build C++23. Asked for by William Emerison Six <billsix@gmail.com>,
2026-12-31, as part of the modernization.
