# Build the C++ as C++23

**Status:** in progress (go-ahead: William Emerison Six <billsix@gmail.com>, 2026-12-31)

**Priority:** 3

**Difficulty:** 2

**Created:** 2026-12-31

## BLUF

`CMakeLists.txt` pins C++17; the maintainer's C++ standard uses C++23. Done means C++23
in `CMakeLists.txt`, the two library features that make the demos plainer in use, and a
build on all three systems.

## Context (read first)

- The C++17 build works on Linux, macOS and Windows
  (`tasks/cmake-verify-macos-windows.md`). Fedora's g++ and Clang build every demo as
  C++23 without a change.
- **`std::numbers::pi`** replaces the hand-written values of pi, some of which have only
  four decimals.
- **`std::format`** replaces `sprintf` into a fixed buffer (menu entries, window
  titles).
- **`std::span` has no use here:** no function of the built demos takes a pointer and a
  count.
- `std::print` is left out: it gains little over `fprintf` and needs newer compilers.
- On Windows CMake turns the setting into the compiler's preview mode.

## Milestones

1. The pin. Check: g++ and Clang build every demo.
2. `std::numbers::pi`. Check: `tools/probe_demo_frames.sh` against the branch's start; a
   demo whose picture changes is looked at.
3. `std::format`. Check: the same, and the menus read as before.
4. The build on macOS and Windows: `tasks/ci-on-three-systems.md`, milestone 2.
