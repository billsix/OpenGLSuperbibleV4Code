# Upgrade gacalc to 0.4.0 in the Python port, and use `with` for OpenGL state

**Status:** blocked

**Blocked on:** gacalc 0.4.0 being on PyPI (the maintainer is releasing it).

**Recheck:**
`curl -fsS https://pypi.org/pypi/gacalc/0.4.0/json >/dev/null && echo cleared`; cleared
when it prints `cleared`.

**Priority:** 5

**Difficulty:** 5

**Created:** 2026-12-31 (William Emerison Six <billsix@gmail.com>, who asked for the
upgrade and for a plan of what should change to use the new functionality)

## BLUF

Move the gacalc pin from 0.2.0 to 0.4.0 in `python/requirements.txt` and
`python/constraints.txt` (part A; no source change expected), then use Python's `with`
where the demos set OpenGL state and put it back (part B): gacalc's
`gacalc.gl.gl_state`, and a small module here for the fixed-function calls it does not
cover. Done means the pin is moved, the demos' set-and-restore pairs are `with` blocks,
and each demo's picture is unchanged.

## Context (read first)

- gacalc's changes: github.com/billsix/geometricalgebra `CHANGELOG.md`, "[0.3.0]" and
  "[0.4.0]". This project skips 0.3.0, whose one break is in `gacalc.gl.cayley_gl`,
  which nothing here imports.
- The previous upgrade: `tasks/archive/2026/12/23/upgrade-gacalc-0.2.0.md`.
- What the port is: a faithful translation of the book's C++ (`python/README.md`,
  `tasks/reference/python-port/translation-guide.md`).

## What 0.4.0 breaks here: nothing found by reading

Fourteen files import gacalc, and all of them only `gacalc.g3`: vectors of floats, `-`,
`cross`, `dot`, `scalar_part`, `abs`, and the coefficients, through
`python/_geometry.py`'s `find_normal` and `plane_equation`. None of that changed.

**Trial against 0.4.0's source (2026-12-31), in the project's own image: nothing
broke.** All 105 modules import, `plane_equation` of the floor triangle gives the same
normal and offset, and the annotation checks report the same count, on 0.2.0 and on
0.4.0.

## Part B: `with` blocks where state is set and put back

**The rule this changes.** The port was held to the C++ call for call. The maintainer
keeps that as a general principle, and decided that here the port may use Python's
features to make the code cleaner (Decisions, below). The demo's structure, names, order
and picture still follow the C++. The C++ gets the same treatment in
`tasks/archive/2026/12/31/cpp-scope-guards-for-gl-state.md`, so the two still read side
by side: use the same names and the same block boundaries in both.

1. **`enabled` / `disabled`.** In 39 files some function both enables and disables the
   same capability (138 pairs, 93 of them in a `render_scene`). Example, the shadow pass
   of `python/chapt05/sphereworld/sphereworld.py`: two `glDisable`, the drawing, two
   `glEnable` become `with gl_state.disabled(GL.GL_DEPTH_TEST, GL.GL_LIGHTING):`. The
   managers put back what was set before, not the opposite. Where a function turns a
   capability on and off without meaning "as it was", or `setup_rc` turns one on for
   good, leave the bare call.
2. **`glPushMatrix` / `glPopMatrix`,** 177 pairs, the largest gain. gacalc's
   `matrix_stack.push_matrix` is for its own stack, not OpenGL's. Add
   `python/_gl_blocks.py` with `pushed_matrix()`, a `contextlib.contextmanager`.
3. **Bindings:** `use_program`, `bound_buffer`, `bound_framebuffer`, `bound_texture`,
   only where the demo already binds 0 again afterwards. These go back to 0, and many
   demos bind a texture once in `setup_rc` and draw with it ever after; wrapping one of
   those makes its objects untextured.

**From doing the C++:** the sky-box demos (`cubemap`, `multitexture`, `thundergl`,
`vbo`) turn texture generation off and on and never had it on beforehand, so a
`disabled` around the sky box loses the reflection: leave those bare. Four demos have
matrix pairs in different blocks (`block`, `motionblur`, `select`, `fboenvmap`). For a
texture capability, the active texture unit has to be the same at both ends of the
block. The list of guards and bare calls: `tasks/reference/gltools-framework.md`
("`gl_state.h`").

**Not used:** `gacalc.gl.matrix_stack.planar_shadow` computes what the copies of
`make_planar_shadow_matrix` compute, but onto gacalc's own matrix stack, and these demos
use OpenGL's. `halfway_vector_normalized`: the demos light with the fixed pipeline or in
GLSL.

## Milestones

1. The port runs on gacalc 0.4.0. Check: `make image`, then `make check`,
   `make type-check` and `make format` exit 0, and `plane_equation` of the floor
   triangle `(0,0,0)`, `(1,0,0)`, `(0,0,-1)` gives the normal `(0, 1, 0)` and offset 0.
2. One demo, `chapt05/sphereworld`, uses the blocks, and a capture of a demo's first
   frame (`glReadPixels` before the first swap, saved under
   `tasks/adhoc/upgrade-gacalc-0.4.0/`) exists. Check: its picture is byte-identical
   before and after.
3. The other demos, a chapter at a time. Check: every demo's first frame is
   byte-identical, and `make check` exits 0. A demo whose picture differs between two
   runs of the same code is named here and looked at by eye.
4. The documents say what the port now is: `python/README.md` and
   `tasks/reference/python-port/translation-guide.md` ("Translation rules"). Check:
   neither says the translation is 1:1 without naming this exception.
5. The voice rewrite of this document.

## Decisions (William Emerison Six <billsix@gmail.com>, 2026-12-31)

1. **The port uses `gl_state`.** The agent had recommended keeping it call for call. The
   maintainer: he likes that as a general principle, but for this case, no; Python's
   features can make the code cleaner. He asked for the C++ to get the equivalent, which
   is `tasks/archive/2026/12/31/cpp-scope-guards-for-gl-state.md`.

## Open questions

None.
