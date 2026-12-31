# The C++ is C++23

**Status:** done, 2026-12-31 (go-ahead: William Emerison Six <billsix@gmail.com>)

`CMakeLists.txt` asks for C++23, and the demos use two library features:

- **`std::numbers::pi`** in place of pi written out by hand.
- **`std::format`** in place of `sprintf` into a fixed buffer, for menu entries and
  window titles. GLUT copies the text, so the result goes straight into the call.

`std::span` was considered and has no use: no function of the built demos takes a
pointer and a count. `std::print` was left out: it gains little over `fprintf` and needs
newer compilers.

## The two demos that keep `3.1415f`

`chapt03/lines` and `chapt03/triangle` add up fractions of pi until they reach it. With
the exact value rounding ended the loop one step early, and triangle's cone lost a
wedge. The picture comparison found it; a comment in each says why the value stays.

## How it was checked

`tools/probe_demo_frames.sh` gives the logs it gave before for every demo but
`chapt18/texfloat`, whose iris choice was repaired in the same branch. The menu entries
and titles of the 11 demos that build them were recorded before and after: the same
text. The builds on macOS and Windows are checked by the first CI run
(`tasks/archive/2026/12/31/ci-on-three-systems.md`).

## Milestones

1. The pin; g++ and Clang build every demo with no change to a source file. Commit:
   `687108c`.
2. `std::numbers::pi`, and
3. `std::format`, in one commit because `bumpmap.cpp` has both: `b9835a6`.
