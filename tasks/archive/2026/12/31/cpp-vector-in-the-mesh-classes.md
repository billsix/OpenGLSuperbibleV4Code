# `std::vector` in the mesh classes

**Status:** done, 2026-12-31 (asked for by William Emerison Six <billsix@gmail.com>)

`CTriangleMesh` and `CVBOMesh` held their arrays with `new` and `delete`, and copying
one would have freed them twice. The arrays are `std::vector`s of `std::array`. A
`CTriangleMesh` can be copied; a `CVBOMesh` owns buffer objects, and copying one does
not compile.

The two classes stay two, though they are nearly the same code: chapter 11 compares the
two ways of drawing.

## Milestones

1. Both classes. Commit: `1d8e772`.

## How it was checked

`tools/probe_demo_frames.sh` on this branch and on `master`, built by the same g++: the
logs of 87 demos are identical in every frame. `chapt18/fboenvmap` does not finish in
the time given; it matches for the frames it reached. Not checked: macOS and Windows
(`tasks/cmake-verify-macos-windows.md`).
