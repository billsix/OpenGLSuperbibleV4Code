# Fix the defects the C++ survey found

**Status:** in progress (go-ahead: William Emerison Six <billsix@gmail.com>, 2026-12-31)

**Priority:** 1

**Difficulty:** 3

## BLUF

The survey for the modernization found code that is wrong, not only old. Done means that
no demo reads out of bounds under AddressSanitizer, a demo that cannot start says why
and exits with a nonzero status, and no string literal is held in a `char*`.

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

## What is wrong

1. `GLFrame::GetMatrix` (`examples/src/shared/glframe.h`) passes three-float vectors to
   `m3dSetMatrixColumn44`, which copies four. All eight sphere-world demos read past the
   end of a local. AddressSanitizer stops at the first report, so run them again after
   the fix. Fix: overloads of `m3dSetMatrixColumn44` cannot tell the two apart (both
   decay to `const float*`), so `GetMatrix` copies its three floats itself.
2. A shader that does not compile, link or validate, and a missing extension, end in
   `exit(0)`, which reports success. `chapt15/shaders` also prints nothing, because its
   messages are commented out.
3. 54 string literals are stored in `char*`, ill-formed since C++11.
4. `m3dDegToHr` has unbalanced parentheses and the hour conversions are inverted.
   Nothing uses the four macros: delete them.
5. `math3d.cpp` gives two double-precision products the wrong names. What it defines as
   `m3dMatrixMultiply44` is the 3x3 product, and the 4x4 one is called
   `m3dMatrixMultiply`, which no header declares. So the declared 4x4 call computes a
   3x3 product without a word, and the declared 3x3 one does not link. No demo calls
   either.
6. `gltLoadShaderPair` and `bLoadShaderFile` have no caller, and test an array against
   `NULL`: delete them.

## Milestones

1. All of the above. Check: the frame probe matches `master`; AddressSanitizer reports
   nothing for the demos it runs.
