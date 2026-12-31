# f(), <cmath>, nullptr, and variables declared where they are used

**Status:** in progress (go-ahead: William Emerison Six <billsix@gmail.com>,
2026-12-31), on the branch `cpp-const-and-small-spellings`

**Priority:** 4

**Difficulty:** 3 (the first milestone is 1; the second is done by reading)

**Created:** 2026-12-31

**Depends on:** `tasks/cpp-const-in-every-demo.md`, which edits the same lines and is
easier to review first

## BLUF

Three spellings that clang-tidy changes by itself, and two that need a reader. Done
means the first-party C++ has them, every demo draws what it drew, and `make lint` fails
on an old spelling.

| Change | clang-tidy check | Count |
| -- | -- | -- |
| `f(void)` becomes `f()` | `modernize-redundant-void-arg` | 164 lines in 89 files |
| `<math.h>` becomes `<cmath>` | `modernize-deprecated-headers` | 86 in 62 files |
| `0` or `NULL` for a pointer becomes `nullptr` | `modernize-use-nullptr` | 42 in 14 files |
| A loop that only reads its elements becomes a range `for` | `modernize-loop-convert` | 53 loops in 23 files |
| A local without a value is declared where it gets one | `cppcoreguidelines-init-variables` | 198 in 46 files |

Clang-tidy's fixes for the first four were applied together on a copy and it builds.

## Context (read first)

- The samples: `git show e566b52`; `ChangeSize` in `chapt18/hdrbloom` shows the last
  row.
- The investigation: `tasks/archive/2026/12/31/cpp-const-and-constexpr-sweep.md`.
- **`0` is right where it is an offset.** With a pixel buffer bound, the last argument
  of `glReadPixels` and `glTexImage2D` counts bytes into the buffer. clang-tidy rewrites
  those too; put `0` back in `chapt18/hdrbloom` (two calls, done in the sample) and
  `chapt18/pixbufobj` (two, spelled `(GLvoid*)0`).
- Read what `modernize-loop-convert` proposes and rename its variables (it makes
  `face_indicie`). Keep an index that the body uses for something else, and a loop whose
  counting is the point of the demo.

## Milestones

1. The first three rows, by clang-tidy, then `make format`; the checks are on in
   `.clang-tidy`, with a `NOLINT` and the reason at the four offsets. Check:
   `make build-c` and `make lint` exit 0; `tools/probe_demo_frames.sh` gives the same 88
   logs as before.
2. The last two rows, by hand. Check: the same.
3. The record.
