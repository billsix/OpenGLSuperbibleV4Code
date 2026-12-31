# One shader loader in place of ten

**Status:** in progress (go-ahead: William Emerison Six <billsix@gmail.com>, 2026-12-31)

**Priority:** 2

**Difficulty:** 4

## BLUF

Ten demos each carry an identical `LoadShaderText` and a `PrepareShader` of 49 to 83
lines. Done means one copy of that code in `examples/src/shared/`, and a `PrepareShader`
in each demo that shows only which shaders it uses.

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

## Decisions (William Emerison Six <billsix@gmail.com>, 2026-12-31)

1. The loading code moves to `shared/`.
2. One demo keeps the full sequence written out, so a reader still sees it:
   `chapt15/shaders`, the book's first shader demo, which creates, compiles, links and
   validates by itself.

## Plan

`examples/src/shared/shader_loader.{h,cpp}`, in the `gltools` library:
`gltLoadShader(type, path)` compiles a file, `gltLinkProgram({shaders…})` links, and
`gltValidateProgram(program)` replaces the validation block that follows each first use.
Each prints the info log and exits with status 1 on failure. The demos keep their
`vShader`, `fShader` and `progObj` names.

Demos: `chapt16/{vertexblend,vertexshaders}`,
`chapt17/{bumpmap,fragmentshaders,imageproc,lighting,proctex}`,
`chapt18/{fbodrawbuffers,hdrbloom,texfloat}`.

## Milestones

1. The loader and the ten demos. Check: the frame probe matches `master`; a broken
   shader file ends a demo with its info log and status 1.
