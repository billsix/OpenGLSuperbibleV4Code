# Names for numbers, `constexpr` for macros, locals where they are used

**Status:** done, 2026-12-31 (asked for by William Emerison Six <billsix@gmail.com>)

- Numeric macros are `constexpr`. `M_PI` in `chapt12/select` stays a macro inside its
  `#ifndef`, since the system may define it.
- A loop counter is declared in its loop wherever nothing reads it afterwards, and a
  local is declared where it is first set.
- The values of 22 menus have names (`MENU_…`), as `constexpr int` and not an
  `enum class`, because GLUT takes and returns plain integers. `chapt01/block`'s steps
  and `chapt17/imageproc`'s pass counts stay numbers: the number is the meaning. The
  menus built from a table of shader names keep their index arithmetic.
- `chapt13/occquery` and `chapt18/texfloat` read their shape and file names from a
  table, in place of switches that listed them again.
- The matrix guards inside another guard's scope are named for what they place.
- `CStopWatch` reads `std::chrono::steady_clock`.

## A defect found on the way

Four demos (`shadowmap`, `fboshadowmap`, `fboenvmap`, `imageproc`) look for the largest
power of two that fits the window. For a height of 0 the search shifted by -1, which is
undefined. It starts at 1, which gives the same answer for every other size. This runs
only on hardware without textures of any size, and a window of height 0 was not tried.

## Milestones

1. All of it. Commit: `235f1c2`.

## How it was checked

`tools/probe_demo_frames.sh` on this branch and on `master`, built by the same g++: the
logs of 87 demos are identical in every frame. `chapt18/fboenvmap` does not finish in
the time given; it matches for the frames it reached. Not checked: macOS and Windows
(`tasks/cmake-verify-macos-windows.md`).
