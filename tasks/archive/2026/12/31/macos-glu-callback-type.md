# The GLU callbacks did not compile on macOS

**Status:** done, 2026-12-31 (asked for by William Emerison Six <billsix@gmail.com>)

`chapt10/florida` stopped the macOS build: "no matching function for call to
'gluTessCallback'". `examples/src/shared/gltools.h` declared `CallBack`, the type the
demos cast a GLU callback to, as `GLvoid (*)(...)` for macOS, the signature of the Xcode
of the book's time. The current SDK takes `GLvoid (*)()`, as Linux does. The declaration
came with the book's source (`e802274`, 2019). Linux and macOS now share one.

`chapt10/nurbs` had the same error, which the build had not reached.

## Milestones

1. One declaration for Linux and macOS. With the old one, Clang on Linux gave the 8
   errors of the macOS build in `florida` and 1 in `nurbs`; with the new one, none.
   Commit: `6fac6c0`.
2. The macOS build succeeds, reported by the maintainer on 2026-12-31.
