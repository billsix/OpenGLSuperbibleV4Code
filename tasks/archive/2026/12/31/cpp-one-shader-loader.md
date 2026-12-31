# One shader loader in place of ten

**Status:** done, 2026-12-31 (asked for by William Emerison Six <billsix@gmail.com>)

`examples/src/shared/shader_loader.{h,cpp}` holds what ten demos of chapters 16 to 18
each had a copy of: about 1000 lines fewer. How to use it:
`tasks/reference/gltools-framework.md`.

## Decisions (William Emerison Six <billsix@gmail.com>, 2026-12-31)

1. The loading code moves to `shared/`.
2. `chapt15/shaders`, the book's first shader demo, keeps the full sequence written out,
   so a reader still sees it once.

## Found on the way

`FinalPass` in `chapt18/hdrbloom` validated the blur program, which it does not use. The
validation was removed there.

## Milestones

1. The loader and the ten demos. A shader with a syntax error, a missing file and a
   program that does not link each end the demo with a message and status 1. Commit:
   `66cbfec`.

## How it was checked

`tools/probe_demo_frames.sh` on this branch and on `master`, built by the same g++: the
logs of 87 demos are identical in every frame. `chapt18/fboenvmap` does not finish in
the time given; it matches for the frames it reached. Not checked: macOS and Windows
(`tasks/cmake-verify-macos-windows.md`).
