# Build and check on Linux, macOS and Windows at every push

**Completed:** 2026-12-31 (asked for by William Emerison Six <billsix@gmail.com>)

`.github/workflows/checks.yml` builds the C++ on the three systems, with both GLUTs, and
runs the gates that need the container. Before it, a file that did not compile on macOS
was found only when someone built there
(`tasks/archive/2026/12/31/macos-glu-callback-type.md`).

- **The Linux jobs only call `make`** (`make check-format`, `make build-c` and the other
  gates), so `make ci-local` runs the same lines here (`tools/ci_local.py`, shared, from
  github.com/billsix/runClaudeInContainer).
- **The macOS and Windows jobs run the two CMake commands of `README.md`,** since a
  `make` target runs in a Linux container.
- **CI compiles there and does not draw:** the runners have no usable OpenGL.

The first run also checked the C++23 change on macOS and Windows
(`tasks/archive/2026/12/31/cpp-move-to-cpp23.md`), which had been built only on Linux.

## Milestones

1. `make check-format`, `make build-c`, `make ci-local` and the workflow. Commit:
   `009e44a`.
2. The workflow on GitHub: all seven jobs passed on the maintainer's push of `00abd81`
   (run 53032687646).
