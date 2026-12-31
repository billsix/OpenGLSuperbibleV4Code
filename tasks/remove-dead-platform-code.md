# Remove code for platforms the demos no longer build on

**Status:** in progress (go-ahead: William Emerison Six <billsix@gmail.com>, 2026-12-31)

**Priority:** 4

**Difficulty:** 1

**Created:** 2026-12-31

## BLUF

The shared library still carries code for PowerPC Macs and for project files that are
gone. Done means it is removed, with every picture unchanged and the build green on the
three systems.

## Context (read first)

- To remove: the big-endian swapping in `gltools.h` and its calls in `gltWriteTGA`; the
  commented-out `CALLBACK` macro and `FREEGLUT_STATIC` in `gltools.h`; the
  `#pragma comment(lib, …)` lines of `chapt18/texfloat`, which name libraries that
  current OpenEXR does not have, while CMake links the right ones;
  `chapt04/transformgl`'s own `<windows.h>`, which `gltools.h` includes first.
- To keep: `Sleep`, which on Windows holds a console window open so that an error can be
  read; the WGL extension test and `wglext.h`, which chapter 19 uses; Carbon in
  `gltools.h`, which chapter 20 uses.

## Milestones

1. All of it. Check: `tools/probe_demo_frames.sh` against the branch's start is
   identical, and `make lint` is clean.
