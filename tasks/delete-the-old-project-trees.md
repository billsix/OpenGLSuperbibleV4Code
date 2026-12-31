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
  differs in a comment. The last, `iris.fs` of `chapt18/texfloat`, is the right one:
  `examples/src/` has a copy of `fancy.fs` under that name, so the demo's "iris" choice
  draws "fancy".
- `tools/gen_chapter_cmake.py` reads the Linux Makefiles to write `examples/cmake/`. It
  goes too, and those files are edited by hand from then on.

## Milestones

1. `iris.fs` is the iris tone mapping. Check: the demo's iris picture differs from its
   fancy one; every other choice is unchanged.
2. The tree is gone and chapter 20's interface files are beside its sources. Check: the
   build gives as many programs as before, and `git grep examples/projects` finds only
   records of the past.
