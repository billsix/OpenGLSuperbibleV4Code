# The GLU callbacks do not compile on macOS

**Status:** blocked (go-ahead: William Emerison Six <billsix@gmail.com>, 2026-12-31)

**Blocked on:** the maintainer's macOS build (milestone 2)

**Recheck:** ask whether that build finished; only a Mac can show it.

**Priority:** 1

**Difficulty:** 1

**Created:** 2026-12-31

## BLUF

On macOS `chapt10/florida` stops the C++ build: "no matching function for call to
'gluTessCallback'". Done means the demos that set a GLU callback compile on macOS, and
the rest of the macOS build is known to work or its next errors are written down.

## Context (read first)

- `examples/src/shared/gltools.h` declares `CallBack`, the type the demos cast a GLU
  callback to. For macOS it was `GLvoid (*)(...)`, the signature of the Xcode of the
  book's time. The current SDK's `glu.h` takes `GLvoid (*)()`, as Linux does. The
  declaration came with the book's source (`e802274`, 2019), so no recent change caused
  the error.
- Two demos use it: `chapt10/florida` (8 calls) and `chapt10/nurbs` (1 call), which has
  the same error waiting.
- `make` stops at the first file that fails, so errors after `florida` have not been
  seen.
- The wider macOS and Windows check is `tasks/cmake-verify-macos-windows.md`.

## Milestones

1. One declaration for Linux and macOS. Check: with the old declaration, Clang on Linux
   gives the errors of the macOS build; with the new one, none. `make lint` is clean and
   both demos draw as before. Commit: `6fac6c0`.
2. The macOS build. Check, by the maintainer on the Mac:
   `cmake --build build/cmake -- -k 2>&1 | grep -E "error:|Error "` prints nothing. `-k`
   goes on past a failure, so one run shows every error left.
