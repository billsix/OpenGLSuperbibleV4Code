# Write const and constexpr in every C++ demo

**Completed:** 2026-12-31, on branch `cpp-const-and-small-spellings`

**Go-ahead:** William Emerison Six <billsix@gmail.com>, 2026-12-31

Every variable that never changes says so, in the 94 first-party files that the Linux
build compiles. A script put the keyword on one declaration at a time and kept it when
the file compiled: 144 globals and 414 locals, the two samples (`e566b52`) included. The
shared headers and four locals in `math3d.cpp` were done by hand. The investigation that
led here is `tasks/archive/2026/12/31/cpp-const-and-constexpr-sweep.md`.

The rule is in `CLAUDE.md`, "Conventions". `make lint` enforces it for locals
(`misc-const-correctness`); no tool reports a global, or a `const` that could be
`constexpr`.

## Milestones

1. The keywords are in every file. Commit: `871b858`.
2. `make lint` fails on a local that could be `const`; shown by taking one out of
   `chapt05/shadow`. Commit: `871b858`.

## Checks

All 88 demos gave the same frames and OpenGL state as before
(`tools/probe_demo_frames.sh`), and `make lint` was clean. macOS and Windows were not
checked: GitHub builds them after a push, and a header there may declare a parameter
without `const`.

The script, `measure_const.py`, is in that commit under
`tasks/adhoc/cpp-const-in-every-demo/`.
