# A picture owns its pixels

**Status:** done, 2026-12-31 (asked for by William Emerison Six <billsix@gmail.com>)

`gltLoadImage` returns a `GltImage`, in place of `gltLoadTGA`'s four output parameters
and a `free` at every call. No built demo calls `malloc` or `free`: the working copies
in `chapt07/imaging`, `chapt07/operations`, `chapt18/fboenvmap`, `chapt18/pixbufobj` and
`chapt18/texfloat` are `std::vector`s too.

`gltLoadTGA` keeps its signature for chapters 19 and 20, which are not built here. Its
file is now closed on every path; before, a file with an unknown format stayed open.

## Milestones

1. The type and its callers. `chapt08/pyramid` with `stone.tga` missing, and with it cut
   short, prints the file's name and exits with 1. Commit: `dedec9e`.

## How it was checked

`tools/probe_demo_frames.sh` on this branch and on `master`, built by the same g++: the
logs of 87 demos are identical in every frame. `chapt18/fboenvmap` does not finish in
the time given; it matches for the frames it reached. Not checked: macOS and Windows
(`tasks/cmake-verify-macos-windows.md`).
