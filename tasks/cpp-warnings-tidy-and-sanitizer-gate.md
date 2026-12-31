# Compiler warnings, clang-tidy and the sanitizers as make targets

**Status:** in progress (go-ahead: William Emerison Six <billsix@gmail.com>, 2026-12-31)

**Priority:** 6

**Difficulty:** 4

## BLUF

Nothing in this repository would have caught the defects of
`cpp-fix-shared-library-defects`. Done means `make lint` (warnings as errors on
first-party code, then clang-tidy) and `make sanitize` (every demo under
AddressSanitizer and UndefinedBehaviorSanitizer) exist, pass, and fail on a planted
defect.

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

1. `make lint`. Check: exit 0 on the branch, nonzero with a planted warning.
2. `make sanitize`. Check: exit 0 on the branch, nonzero with the `GetMatrix` defect put
   back.
