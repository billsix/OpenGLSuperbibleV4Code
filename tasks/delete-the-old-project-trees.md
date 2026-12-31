# The per-platform project trees were deleted

**Status:** done, 2026-12-31 (go-ahead: William Emerison Six <billsix@gmail.com>)

`examples/projects/` held the book's Makefiles, Xcode and Visual Studio projects (1,488
files, 164 MB). None had built since GLee was deleted, and CMake builds the demos on
Linux, macOS and Windows. Git has the tree at `d6a9e96`.

## What was kept

Compared by content with the rest of the repository, the tree alone held two things that
are not build files:

- the interface files (`*.lproj`, `Info.plist`) of chapter 20's four Mac programs. They
  are beside the sources now, in `examples/src/chapt20/`.
- the right `iris.fs` of `chapt18/texfloat`, in the Microsoft tree. The one in
  `examples/src/` did the arithmetic of `whitebalance.fs`, so two of the demo's four
  choices drew the same picture.

Three older shaders of `chapt16/vertexshaders` were not kept.

`tools/gen_chapter_cmake.py`, which read the Linux Makefiles, went too:
`examples/cmake/` is edited by hand.

## Milestones

1. `iris.fs` is the iris tone mapping: identical to whitebalance to the pixel before,
   and different after. Commit: `d6a9e96`.
2. The tree is gone; the build has the same 88 demos. Commit: `a3e77d1`.
