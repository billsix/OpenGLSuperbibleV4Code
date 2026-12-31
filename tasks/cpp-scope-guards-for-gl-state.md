# C++ scope guards for the OpenGL state the demos set and put back

**Status:** in progress

**Priority:** 5

**Difficulty:** 6

**Created:** 2026-12-31. **Asked for by** William Emerison Six <billsix@gmail.com>:
"make a task in OpenGLSuperBibleV4Code to use C++ RAII, or whatever from C++ would allow
similar features" (similar to the context managers the Python port is getting).

**Related:** `tasks/upgrade-gacalc-0.4.0.md`, part B, does the same to the Python port.
The two halves use the same names and the same block boundaries.

## BLUF

A demo that changes OpenGL state and puts it back does so with two calls that a reader
has to match up: `glPushMatrix` … `glPopMatrix`, `glDisable` … `glEnable`. In C++ an
object can make the first call in its constructor and the second in its destructor
(RAII), so the braces around it show how long the change lasts. This task adds one small
header of such guards and uses it in the demos. Done means the set-and-restore pairs in
the CMake-built demos are guards, and each demo's picture is unchanged.

## Context (read first)

- **This changes a rule.** `CLAUDE.md` says of `examples/`: "don't refactor or
  modernize", and to keep source edits minimal so the code stays like the book. The
  maintainer asked for this exception. Milestone 1 writes it into `CLAUDE.md`; nothing
  else about the C++ is modernized.
- `tasks/reference/architecture-overview.md` (the standard demo skeleton),
  `tasks/reference/gltools-framework.md` (`examples/src/shared/`), and the shared
  documents of github.com/billsix/runClaudeInContainer:
  `tasks/reference/opengl-program-structure.md` ("Rule 2") and
  `tasks/reference/coding-standards/cpp-coding-standard.md` ("Ownership and lifetime").
- The Python managers these mirror: github.com/billsix/geometricalgebra
  `src/gacalc/gl/gl_state.py`.

## What is there (counted 2026-12-31 in `examples/src/`)

| Calls | Count |
| -- | -- |
| `glPushMatrix` / `glPopMatrix` | 224 / 224, in 98 functions |
| `glEnable` / `glDisable` | 466 / 194; 162 times a function does both to one capability, in 39 files |
| `glBindTexture`, `glUseProgram`, `glBindBuffer`, `glBindFramebufferEXT` | 163, 37, 27, 20 |
| `glBegin` / `glEnd` | 149 / 149 |
| `glEnableClientState` / `glDisableClientState` | 22 / 19 |
| `glPushAttrib` / `glPopAttrib` | 3 / 3 |

**The gain is readability, not a bug fixed.** None of the 98 functions that push a
matrix has a `return` or an `exit` in it, so none skips its pop today.

## Design

One header, `examples/src/shared/gl_state.h`, already on every demo's include path. Each
guard is a class whose copy constructor and copy assignment are deleted:

```cpp
// Turns capabilities off for the enclosing block; afterwards each is as it was.
{
  const gl_state::Disabled flat_and_on_top{GL_DEPTH_TEST, GL_LIGHTING};
  const gl_state::PushedMatrix shadow_matrix;
  glMultMatrixf(mShadowMatrix);
  DrawInhabitants(1);
}
```

| Guard | Constructor | Destructor |
| -- | -- | -- |
| `PushedMatrix` | `glPushMatrix` | `glPopMatrix` |
| `Enabled`, `Disabled` | reads each with `glIsEnabled`, then sets it | puts each back as it was |
| `UsedProgram`, `BoundTexture`, `BoundBuffer`, `BoundFramebuffer` | binds | binds 0 |

- **A guard has to have a name.** `gl_state::PushedMatrix{};` makes an object that is
  destroyed at the semicolon, so the pop comes before the drawing. Mark the constructors
  `[[nodiscard]]` so that the compiler warns, and check that it does.
- **Two guards in one block are undone in reverse order,** which is what nested pushes
  need.
- **`glMatrixMode` must be the same at the end of a `PushedMatrix` block** as at its
  start; the pop acts on whichever stack is current then.
- **`exit()` does not run the destructors of local objects.** That is harmless here,
  since the program is ending.
- **Set the language standard.** `CMakeLists.txt` names none, so each compiler uses its
  default. C++17 is enough; set `CMAKE_CXX_STANDARD`.
- **Considered instead:** a function that takes the drawing as a lambda,
  `with_disabled({GL_LIGHTING}, [&] { … });`. It cannot be left unnamed by mistake, but
  it wraps every body in lambda syntax that a reader of the book has not met.

**Leave alone:** a capability turned on for good in `SetupRC`; a binding the demo does
not undo (a texture bound once in `SetupRC` and used ever after would be lost);
`chapt19`, `chapt20` and `chapt22` where the CMake build does not build them here, since
a change there could not be tested; the shared GLTools library and the vendored code.

## Milestones

1. The header exists, `chapt05/sphereworld` uses it, `CLAUDE.md` states the exception,
   and a first-frame capture exists: a small library loaded with `LD_PRELOAD` that wraps
   `glutSwapBuffers`, saves the first frame with `glReadPixels` and exits (source in
   `tasks/adhoc/cpp-scope-guards-for-gl-state/`). Check: the CMake build has no new
   warning, `sphereworld`'s picture is byte-identical before and after, and an unnamed
   guard makes the compiler warn.
2. `PushedMatrix` in every built demo, a chapter at a time. Check: the build passes and
   every first frame is byte-identical.
3. `Enabled` and `Disabled`. Check: the same, and the demos whose keys or menus switch a
   capability are tried in both settings.
4. The bindings, where the demo already goes back to 0. Check: the same.
5. The voice rewrite of this document, and of `tasks/reference/gltools-framework.md`'s
   entry for the header.

A demo whose first frame differs between two runs of the same code is named here and
looked at by eye. `tools/run_cmake_demos_xvfb.sh` captures the screen after five
seconds, which shows that a demo still runs, not that its picture is the same. The macOS
and Windows builds are not verified here (`tasks/cmake-verify-macos-windows.md`).

## Decisions (William Emerison Six <billsix@gmail.com>, 2026-12-31)

Both were the agent's recommendations, which he took.

1. **`glBegin` / `glEnd` get no guard.** The two are a few lines apart, and they are
   what the early chapters teach.
2. **Every built demo changes, the first chapters included.** The book itself still
   shows the bare calls.

## Open questions

None.
