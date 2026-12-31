# Build and check on Linux, macOS and Windows at every push

**Status:** in progress (go-ahead: William Emerison Six <billsix@gmail.com>, 2026-12-31)

**Priority:** 2

**Difficulty:** 3

**Created:** 2026-12-31

## BLUF

The repository has no CI, so a file that does not compile on macOS is found only when
someone builds there (`tasks/archive/2026/12/31/macos-glu-callback-type.md`). Done means
a GitHub workflow that builds the C++ on the three systems, with both GLUTs, and runs
the gates that need the container.

## Context (read first)

- The Linux gates are `make` targets (`Makefile`), so their jobs only call `make`. A
  `make` target runs in a Linux container and cannot build for macOS or Windows; those
  jobs run the two CMake commands of `README.md`.
- CI compiles there and does not draw: the runners have no usable OpenGL.
- `make format` rewrites files. CI needs a target that fails on a difference.
- `tools/ci_local.py` (shared, from github.com/billsix/runClaudeInContainer) runs the
  workflow's `make` lines locally, as `make ci-local`.

## Milestones

1. `make check-format`, `make build-c` and `make ci-local`, and the workflow. Check:
   `make ci-local` reports every Linux job as PASS and the others as NOT RUN.
2. The workflow on GitHub. Check, after the maintainer's push: every job is green at
   `https://api.github.com/repos/billsix/OpenGLSuperbibleV4Code/actions/runs`.
