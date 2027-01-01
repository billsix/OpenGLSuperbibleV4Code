# C++ scope guards for the OpenGL state the demos set and put back

**Done** 2026-12-31. Asked for by William Emerison Six <billsix@gmail.com>: "make a task
in OpenGLSuperBibleV4Code to use C++ RAII, or whatever from C++ would allow similar
features" (similar to the context managers the Python port is to get in
`tasks/archive/2026/12/31/upgrade-gacalc-0.4.0.md`, part B).

A demo that changed OpenGL state and put it back did so with two calls that a reader had
to match up. 68 of the demos that CMake builds now use the guards of
`examples/src/shared/gl_state.h`, whose closing brace is the undo. The gain is
readability; no bug was fixed. What each guard does and where the bare calls stay:
`tasks/reference/gltools-framework.md` ("`gl_state.h`"). The rule for new code:
`CLAUDE.md` ("Conventions").

## Milestones

1. `4bff45a`: the header, `chapt05/sphereworld`, C++17 set in `CMakeLists.txt`, the
   exception in `CLAUDE.md`, and the frame probe.
2. `39317f7`: `PushedMatrix` for 176 pairs (8 of them in commented-out code), 171
   converted by a script. Seven pairs stayed bare.
3. `6428f4e`: `Enabled`, `Disabled` and one `PushedAttributes`, in 24 files.
4. `724f30c`: `UsedProgram`, `BoundBuffer` and `BoundFramebuffer`, in six demos of
   chapters 17 and 18. A planned `BoundTexture` was not written: no demo had a clear
   block for it.
5. This record.

## Decisions (William Emerison Six <billsix@gmail.com>, 2026-12-31)

1. `glBegin` / `glEnd` get no guard: the two are a few lines apart, and they are what
   the early chapters teach.
2. Every built demo changed, the first chapters included, although the book still shows
   the bare calls.

A function that takes the drawing as a lambda was considered and declined: it wraps
every body in syntax a reader of the book has not met.

## How it was checked

`tools/probe_demo_frames.sh` drove each demo through its menu entries, its keys and the
mouse, and logged a hash of the picture and the OpenGL state after every frame, before
the change and after each milestone.

- **84 demos gave identical logs, start to finish.** `chapt18/fboenvmap`, slow in
  software, was identical for its first 31 frames after milestones 2 and 3 (its menu
  entries are among them), and for its first 17 after milestone 4.
- The probe caught one wrong conversion (the four sky-box demos, now bare), and a build
  with clang++ caught an `int` narrowing that would have stopped the macOS build.
- g++ gives no new warning, and clang++ compiles every demo it can link here.
- In the project's container every demo builds, the two `chapt21` programs included, the
  format gate is clean, and the same 84 logs are identical to the ones from before the
  change.

**Not checked:** macOS and Windows (`tasks/cmake-verify-macos-windows.md`), and the
pictures of the two `chapt21` programs, which did not change. `chapt10/bezier`,
`chapt19`, `chapt20` and `chapt22` are not built here and were left alone.
