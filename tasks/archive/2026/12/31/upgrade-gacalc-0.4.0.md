# Upgrade gacalc to 0.4.0 in the Python port, and use `with` for OpenGL state

**Completed:** 2026-12-31, on branch `python-port-gacalc-0.4.0`

**Asked for by:** William Emerison Six <billsix@gmail.com>, 2026-12-31, together with a
plan of what should change to use the new functionality

gacalc went from 0.2.0 to 0.4.0 in `python/requirements.txt` and
`python/constraints.txt`, and PyOpenGL and PyOpenGL-accelerate from 3.1.10 to 4.0.0, the
version gacalc is tested with. No source change was needed for either. Then the port's
set-and-restore pairs became `with` blocks.

- **Where:** in the places where the C++ demos have the guards of
  `examples/src/shared/gl_state.h`
  (`tasks/archive/2026/12/31/cpp-scope-guards-for-gl-state.md`), so the two read side by
  side. 172 matrix pairs use `python/_gl_blocks.py`'s `pushed_matrix()`; capabilities,
  programs, buffers and framebuffers use `gacalc.gl.gl_state`.
- **Blocks the C++ does not have:** picking by color in `chapt12` (`moons`, `planets`,
  `select`), which is the port's own, and `chapt19/SphereWorld32`, whose C++ is not
  built here.
- **Left as bare calls:** the rule and the demos are in
  `tasks/reference/python-port/translation-guide.md` ("Translation rules"). `texgen` is
  one the C++ does guard: the port turns texture generation off at the end of a frame
  for its menu bar, so at the start of the next one it is not on, and a block would lose
  the reflection.
- **Moved lines:** in `chapt14/shadowmap` and `chapt18/fboshadowmap` the calls that end
  the shadow pass are in another order, so that the blocks nest. They only set state.

## Decision (William Emerison Six <billsix@gmail.com>, 2026-12-31)

**The port uses `gl_state`.** The agent had recommended keeping it call for call. The
maintainer likes that as a general principle, but for this case, no: Python's features
can make the code cleaner. He asked for the C++ to get the equivalent.

## Milestones

1. The port runs on gacalc 0.4.0. Commit: `c834dec`
2. `chapt05/sphereworld` uses the blocks, and a capture of a demo's frames exists.
   Commit: `cc995d2`
3. The other demos. Commit: `cc995d2`, the same one, since one script converted them all
   (`tasks/adhoc/upgrade-gacalc-0.4.0/convert_pairs.py`, in git history).
4. The documents say what the port now is. Commit: `cc995d2`
5. This record.

## Checks

- `tools/capture_python_demos.sh` (kept, for the next change of this kind) records the
  picture and the OpenGL state of 45 frames of each of the 101 programs, with a fixed
  clock and scripted keys. The files are identical between two runs of the same code,
  between the old and new packages, and before and after the blocks. Eight programs end
  before frame 45, in every version alike: `chapt03/single` draws one frame, and seven
  in chapters 19, 20 and 22 only print why there is no Python version.
- All 106 modules import, every binding is annotated, ruff is clean.
- Not checked: picking with the mouse, a real display, macOS, Windows.
