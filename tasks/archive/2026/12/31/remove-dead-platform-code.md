# Code for platforms the demos no longer build on was removed

**Status:** done, 2026-12-31 (go-ahead: William Emerison Six <billsix@gmail.com>)

Removed: the byte swapping for big-endian (PowerPC) Macs in `gltools.h` and
`gltWriteTGA`; two commented-out macros in `gltools.h`; the library names in
`chapt18/texfloat`'s source, which current OpenEXR does not have; and
`chapt04/transformgl`'s own `<windows.h>`, which `gltools.h` includes.

Kept on purpose: `Sleep`, which on Windows holds a console window open so that an error
can be read; the WGL extension test and `wglext.h`, for chapter 19; and Carbon in
`gltools.h`, for chapter 20.

The builds on macOS and Windows are checked by the first CI run
(`tasks/archive/2026/12/31/ci-on-three-systems.md`).

## Milestones

1. All of it. The logs of `tools/probe_demo_frames.sh` are identical for all 88 demos,
   and `make lint` is clean. Commit: `c14bf48`.
