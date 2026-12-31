# An image type that owns its pixels

**Status:** in progress (go-ahead: William Emerison Six <billsix@gmail.com>, 2026-12-31)

**Priority:** 3

**Difficulty:** 4

## BLUF

`gltLoadTGA` returns `malloc`ed memory through a pointer and four out-parameters; no
caller checks it, and every caller must `free` it. Done means the demos call
`gltLoadImage(name)`, which returns one object that owns its pixels, or says which file
it could not read and exits.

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

## Plan

- `struct GltImage { GLint width, height, components; GLenum format; std::vector<GLubyte> pixels; }`
  and `GltImage gltLoadImage(const char*)` in `gltools.h`.
- A demo cannot go on without its picture, so the loader reports and exits with status 1
  where the failure is found, in place of a check in every caller.
- `gltLoadTGA` keeps its signature for chapters 19 and 20, as a wrapper on the same
  reader. The reader closes the file on every path.
- The rest of the `malloc`/`free` pairs in the built demos and in `gltWriteTGA` become
  `std::vector`.

## Milestones

1. The type, the loader and every built demo. Check: the frame probe matches `master`;
   no `malloc` is left in built first-party C++ outside the `gltLoadTGA` wrapper; a
   missing file ends the demo with its name and status 1.
