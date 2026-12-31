# Names for numbers, constexpr for macros, locals where they are used

**Status:** in progress (go-ahead: William Emerison Six <billsix@gmail.com>, 2026-12-31)

**Priority:** 5

**Difficulty:** 5

## BLUF

Small changes that make the demos easier to read. Done means: no numeric `#define` in
the built demos, menu entries with names in place of the numbered `case`s, a loop
variable declared in its loop, `CStopWatch` on `std::chrono::steady_clock`, and no scope
guard that hides an outer one.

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

## Decisions

- Menu entries are `constexpr int`, not an `enum class`: GLUT takes and returns plain
  `int`, so a scoped enum would need a cast at every `glutAddMenuEntry`.
- Left alone: `glBegin`, the shape of `SetupRC` / `RenderScene` / `ChangeSize` and their
  globals (GLUT callbacks take no user data), the `M3DVector3f` arrays, Hungarian names,
  C casts, `NULL`.

## Milestones

1. `constexpr`, loop variables and the stopwatch.
2. Menu names.
3. Guard names: a nested `PushedMatrix` is named for what it places. Check: Clang's
   `-Wshadow` reports no first-party code.

Check for each: the frame probe matches `master`.
