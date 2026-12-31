# Delete the per-platform project trees

**Status:** in progress (go-ahead: William Emerison Six <billsix@gmail.com>, 2026-12-31)

**Priority:** 1

**Difficulty:** 2

**Created:** 2026-12-31

## BLUF

`examples/projects/` (Makefiles, Xcode and Visual Studio projects; 1,488 files, 164 MB)
has not built since GLee was deleted, and CMake builds the demos on Linux, macOS and
Windows. Done means the tree is gone, nothing refers to it as present, and whatever it
alone held that is not a build file is kept.

## Context (read first)

- Compared by content with the rest of the repository, the tree alone holds, besides
  build files: the interface files (`*.lproj`, `Info.plist`) of chapter 20's four Mac
  programs, and seven shader files that differ from `examples/src/`.
- Three of those shaders (`chapt16/vertexshaders`) are older versions, and `combine.fs`
  differs in a comment. The last, the Microsoft tree's `iris.fs` of `chapt18/texfloat`,
  is the right one: the one in `examples/src/` does the arithmetic of `whitebalance.fs`,
  so two of the demo's four choices drew the same picture.
- `tools/gen_chapter_cmake.py` reads the Linux Makefiles to write `examples/cmake/`. It
  goes too, and those files are edited by hand from then on.

## Milestones

1. `iris.fs` is the iris tone mapping. Check: the demo's iris picture differs from its
   whitebalance one. Commit: `d6a9e96`.
2. The tree is gone and chapter 20's interface files are beside its sources. Check: the
   build gives as many programs as before, and `git grep examples/projects` finds only
   records of the past.
