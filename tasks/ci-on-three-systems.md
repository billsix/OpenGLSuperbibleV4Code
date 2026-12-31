# Build and check on Linux, macOS and Windows at every push

**Status:** blocked (go-ahead: William Emerison Six <billsix@gmail.com>, 2026-12-31)

**Blocked on:** the first run on GitHub, which the maintainer's push starts (milestone
2\)

**Recheck:**
`curl -s https://api.github.com/repos/billsix/OpenGLSuperbibleV4Code/actions/runs?per_page=1`
shows a run of `checks` with `"conclusion": "success"`.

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

- **The first run also checks the C++23 change** on macOS and Windows
  (`tasks/archive/2026/12/31/cpp-move-to-cpp23.md`): it was built only on Linux.

## Milestones

1. `make check-format`, `make build-c` and `make ci-local`, and the workflow. Check:
   `make ci-local` reports every Linux job as PASS and the others as NOT RUN. Commit:
   `009e44a`.
2. The workflow on GitHub. Check, after the maintainer's push: every job is green at
   `https://api.github.com/repos/billsix/OpenGLSuperbibleV4Code/actions/runs`.
