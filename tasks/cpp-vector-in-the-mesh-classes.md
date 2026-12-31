# std::vector in the two mesh classes

**Status:** in progress (go-ahead: William Emerison Six <billsix@gmail.com>, 2026-12-31)

**Priority:** 4

**Difficulty:** 2

## BLUF

`CTriangleMesh` and `CVBOMesh` manage four `new[]` arrays by hand, and a copy of either
would free them twice. Done means `std::vector` members, no `new` or `delete[]`, and a
`CVBOMesh` that cannot be copied (it owns OpenGL buffers).

## Context (read first)

- `CLAUDE.md` ("Conventions"): the rule against modernizing `examples/`, and the
  exceptions the maintainer has made to it.
- `tasks/reference/gltools-framework.md`: what is in `examples/src/shared/`.
- The survey behind this task (2026-12-31) read the shared library, sampled the demos,
  compiled everything with Clang's `-Wall -Wextra -Wshadow`, and ran 85 demos under
  AddressSanitizer.
- `tools/probe_demo_frames.sh` compares two builds frame by frame (picture and OpenGL
  state). Build `master` and the branch with the same compiler and `diff` the logs.
- Chapters 19, 20 and 22 are Windows, macOS and OpenGL ES programs that no build here
  compiles. They are not edited, and what they call in `shared/` keeps working.

## Milestones

1. Both classes. Check: the frame probe matches `master` for `chapt11/thundergl` and
   `chapt11/vbo`; AddressSanitizer is quiet on both.
