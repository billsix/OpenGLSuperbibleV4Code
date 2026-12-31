# Defects in the shared library

**Status:** done, 2026-12-31 (asked for by William Emerison Six <billsix@gmail.com>)

## What was wrong, and what was done

- `GLFrame::GetMatrix` copied four floats out of three-float vectors, an out-of-bounds
  read in every demo that placed an object with a `GLFrame`. It copies three.
- The double version of the 4x4 matrix product computed a 3x3 product, and the double
  3x3 product did not link: the two definitions had each other's names. No demo calls
  either; both were checked against products worked out separately.
- A demo that could not load a file or a shader exited with status 0. It exits with 1.
  The quit keys, and closing the window of `chapt21/GLXBasics`, still exit with 0.
- `chapt15/shaders` prints its shader errors on stderr.
- Removed, with no callers: the hour-angle macros (whose conversions were backwards),
  `gltLoadShaderPair`, `bLoadShaderFile` and `MAX_SHADER_LENGTH`.
- `CLAUDE.md` ("Conventions") says what stays as in the book and what is modern C++.

## Left as it is

72 lines of the demos are tests like `if (key > 356.0f) xRot = 0.0f;`, where the book
must have meant `xRot`. No key code is that large, so the test never succeeds, and
nothing is lost: OpenGL takes any angle.

## Milestones

1. The defects. Commit: `84edfbc`.

## How it was checked

`tools/probe_demo_frames.sh` on this branch and on `master`, built by the same g++: the
logs of 87 demos are identical in every frame. `chapt18/fboenvmap` does not finish in
the time given; it matches for the frames it reached. Not checked: macOS and Windows
(`tasks/cmake-verify-macos-windows.md`).
