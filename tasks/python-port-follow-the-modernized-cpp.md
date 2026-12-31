# Bring the Python port up to the modernized C++

**Status:** approved, not started (go-ahead: William Emerison Six <billsix@gmail.com>,
2026-12-31)

**Depends on:** `tasks/upgrade-gacalc-0.4.0.md`, which edits the same files and goes
first

**Priority:** 5

**Difficulty:** 4

**Created:** 2026-12-31 (William Emerison Six <billsix@gmail.com>, who asked for a
follow-up on whatever the C++ work of that day also means for the port)

## BLUF

The C++ demos were modernized on 2026-12-31. The Python port was written from the older
C++ and repeats some of what was cleaned up. Done means one shader loader, one picture
loader, one `make_planar_shadow_matrix` and named menu values in `python/`, with every
demo's picture unchanged.

**No defect of the C++ carries over**, so nothing here is urgent. It was checked: a
shader that does not compile raises in PyOpenGL's `compileShader`, a program that does
not link exits with 1, a missing picture raises, `hdrbloom.py` never validated the wrong
program, and no demo has the power-of-two search that shifted by -1.

## Context (read first)

- `python/README.md` and `tasks/reference/python-port/translation-guide.md`: how the
  port follows the C++.
- What changed in the C++, and why: `tasks/archive/2026/12/31/cpp-one-shader-loader.md`,
  `cpp-image-type-for-targa-files.md` and `cpp-names-and-constants.md` in the same
  directory. The result is described in `tasks/reference/gltools-framework.md`.
- `tasks/upgrade-gacalc-0.4.0.md`, part B, turns OpenGL set-and-restore pairs into
  `with` blocks in the same files. **Do that one first**: it is approved, it touches
  more lines, and the two would otherwise conflict.
- The Python standard: python-coding-standard.md in
  github.com/billsix/runClaudeInContainer (every binding annotated). `make type-check`,
  `make check` and `make format` are the gates.
- The shared modules are `python/_common.py`, `python/_geometry.py` and
  `python/_primitives.py`; a demo imports from them already.

## What to change

1. **One shader loader.** Ten demos have a `prepare_shader` of 14 to 22 lines that
   reads, compiles, attaches, links and checks: `chapt16/{vertexblend,vertexshaders}`,
   `chapt17/{bumpmap,fragmentshaders,imageproc,lighting,proctex}`,
   `chapt18/{fbodrawbuffers,hdrbloom,texfloat}`. Put `load_shader(kind, path)` and
   `link_program(*shaders)` in a new `python/_shader_loader.py`, the names of the C++
   without the `glt`. `chapt15/shaders/shaders.py` keeps the sequence written out, as
   its C++ does. The port calls `glValidateProgram` nowhere, and stays that way
   (decision 2).
2. **One picture loader.** 23 demos call `imageio.v3.imread` and then flip the rows and
   choose the format by themselves; only `chapt01/block/Block.py` has it as a function,
   `load_tga_texture`. Read each before replacing it: some flip with `np.flipud` in the
   same line and some do it later.
3. **One `make_planar_shadow_matrix`.** Ten demos define it. It belongs in
   `python/_geometry.py`, next to `plane_equation`.
4. **Names for menu values.** `chapt07/operations`, `chapt09/pointsprites`,
   `chapt09/texgen` and `chapt11/starrynight` compare a mode with bare numbers. Use the
   names their C++ has (`MENU_FLIP_PIXELS`, `MENU_POINT_SPRITES`, …). `chapt01/block`'s
   steps stay numbers, as in the C++.

## Milestones

1. The shader loader. Check: the ten demos draw the same picture as before, and a syntax
   error in a shader file ends one with the file's name and a nonzero status.
2. The picture loader. Check: the same pictures; a missing file is named.
3. The shadow matrix and the menu names. Check: the same pictures; `make check` and
   `make type-check` clean.

`tools/run_python_demos_xvfb.sh` runs the demos without a display. Compare against
pictures taken before the first change, with the same image.

## Decisions (William Emerison Six <billsix@gmail.com>, 2026-12-31)

1. This starts once the gacalc upgrade in this repository is done.
2. The port does not validate its programs, though the C++ does: on a desktop driver
   validation finds nothing that linking did not, and it is one more thing on the page.
