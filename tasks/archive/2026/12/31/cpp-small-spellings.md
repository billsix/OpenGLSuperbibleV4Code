# f(), nullptr, range for, and variables declared where they are used

**Completed:** 2026-12-31, on branch `cpp-const-and-small-spellings`

**Go-ahead:** William Emerison Six <billsix@gmail.com>, 2026-12-31

Four spellings changed in the first-party C++, and one planned change was dropped.

| Change | How | In `make lint` |
| -- | -- | -- |
| `f(void)` became `f()` | clang-tidy, the headers by hand | `modernize-redundant-void-arg` |
| `0` or `NULL` for a pointer became `nullptr` | clang-tidy | `modernize-use-nullptr` |
| A loop that visits elements became a range `for` | by hand, with named elements | `modernize-loop-convert` |
| A local is declared where it gets its value | a script and by hand | no |

## What stayed, and why

- **`<math.h>` and the other C headers.** The plan was `<cmath>`. The demos call `sin`
  and `fabs` by their bare names, and with `<cmath>` alone libstdc++ has only the
  `double` versions under those names: `sin(1.0f)` changed type and `abs(1.5f)` was the
  integer one. The `.h` headers are the ones that supply bare names.
- **`0` for an offset into a bound buffer:** two calls in `chapt18/pixbufobj`, two in
  `chapt18/hdrbloom`, four in `shared/VBOMesh.cpp`, each marked for clang-tidy.
- **A variable that a call fills in, or that both arms of an `if` set,** is still
  declared without a value.

## Milestones

1. The first two rows. Commit: `71ab15e`.
2. The last two rows; most of the moved declarations are `const`. Commit: `0c3ebec`.

## Checks

After each milestone all 88 demos gave the same frames and OpenGL state as before
(`tools/probe_demo_frames.sh`) and `make lint` was clean. After the second,
`make sanitize` reported nothing in 88 demos. macOS and Windows were not checked.
