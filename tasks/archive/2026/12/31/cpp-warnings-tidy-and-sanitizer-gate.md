# `make lint` and `make sanitize`

**Status:** done, 2026-12-31 (asked for by William Emerison Six <billsix@gmail.com>)

Nothing in this repository would have caught the defects of
`tasks/archive/2026/12/31/cpp-fix-shared-library-defects.md`. Two targets now do.

- `make lint` (`tools/lint_cpp.sh`): Clang's warnings as errors on first-party code (the
  `SB4_LINT` option of `examples/CMakeLists.txt`; the vendored headers are system
  headers), then clang-tidy with `.clang-tidy`. About 10 seconds.
- `make sanitize` (`tools/sanitize_demos.sh`): every demo under AddressSanitizer and
  UndefinedBehaviorSanitizer, with the frame probe's input. About a minute. It fails too
  when a demo draws nothing. Leaks are not checked.

Both run in the project's container and are clean on the branch: 88 demos, no report.
The two `chapt21` programs are built and checked by both, but `GLXBasics` has no GLUT,
so its frames are not counted.

## Proof that they fail

With `GetMatrix` copying four floats again, `make sanitize` names `glframe.h` and exits
with 1, and clang-tidy reports the same line without running anything. A shadowed name
and a switch without a default each make `make lint` exit with 1.

## Milestones

1. `make lint`. Commit: `208959d`.
2. `make sanitize`. Commit: `62dcf00`.

## How it was checked

`tools/probe_demo_frames.sh` on this branch and on `master`, built by the same g++: the
logs of 87 demos are identical in every frame. `chapt18/fboenvmap` does not finish in
the time given; it matches for the frames it reached. Not checked: macOS and Windows
(`tasks/cmake-verify-macos-windows.md`).
