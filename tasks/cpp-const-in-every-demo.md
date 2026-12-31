# Write const and constexpr in every C++ demo

**Status:** in progress (go-ahead: William Emerison Six <billsix@gmail.com>,
2026-12-31), on the branch `cpp-const-and-small-spellings`

**Priority:** 3

**Difficulty:** 2

**Created:** 2026-12-31

## BLUF

A script writes `const` or `constexpr` on every variable that never changes, wherever
the compiler accepts it. Done means the 94 first-party files that Linux builds have it,
every demo draws what it drew, and `make lint` fails on a new local that could be
`const`.

**The whole sweep was tried on a copy on 2026-12-31 and it holds:** 142 globals became
`constexpr` and 2 `const`; 412 locals are `const`, 80 of them `constexpr`. It builds
with g++ and Clang, `make lint` is clean, and all 88 demos give the same frames.

## Context (read first)

- The samples: `git show e566b52` (`chapt05/shadow`, `chapt18/hdrbloom`).
- The investigation, with what was turned down:
  `tasks/archive/2026/12/31/cpp-const-and-constexpr-sweep.md`.
- The script: `tasks/adhoc/cpp-const-in-every-demo/measure_const.py`. Its docstring says
  how to run it; it takes about 70 seconds, in this project's container.

## Milestones

1. The script's output, for every file, then `make format`. Check: `make build-c` and
   `make lint` exit 0, and `tools/probe_demo_frames.sh` gives the same log for the 88
   demos as a build of the commit before.
2. `misc-const-correctness` is on in `.clang-tidy`. Check: `make lint` is clean, and it
   fails when one `const` is taken out of a demo.
3. The record. After the maintainer pushes, GitHub's macOS and Windows builds: a header
   there may declare a parameter without `const`, as `gluTessCallback` differed.

## Notes for the work

- Read the changed pointers by hand: `constexpr const char* names[]` has both words
  because the letters and the pointers are each constant.
- No tool reports a new global that could be `constexpr`; the rule goes in `CLAUDE.md`,
  "Conventions".
