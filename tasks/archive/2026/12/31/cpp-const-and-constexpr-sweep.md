# How much further the C++ can be modernized, starting with const and constexpr

**Completed:** 2026-12-31, on branch `cpp-const-and-constexpr-sweep`

**Asked for by:** William Emerison Six <billsix@gmail.com>, 2026-12-31, as an
investigation

There was a lot left. The earlier work covered the shared library, file loading, memory
and named constants; no pass had gone through the demos for `const`. Two demos were
converted as samples, two follow-on tasks hold the changes worth making, and the rest is
left with a reason.

## Is there a tool?

- **For `const` locals, yes:** clang-tidy's `misc-const-correctness` finds and writes
  them. It writes `float const x`; clang-format with `QualifierAlignment: Left` turns
  that into the house form.
- **For `constexpr`, and for globals that never change, no.** The script
  `measure_const.py` (removed after the sweep; it is in the commit that the sweep's
  record names) puts the keyword on one declaration at a time and keeps it when the file
  compiles.

## What to do with each kind (the agent's recommendation)

The sweep of `const` and `constexpr` and clang-tidy's four other fixes were each applied
to a copy of every first-party file that the Linux build compiles. The numbers are from
there.

| Change | Count | Decision |
| -- | -- | -- |
| `constexpr` or `const` on a global | 144 | do it: `tasks/archive/2026/12/31/cpp-const-in-every-demo.md` |
| `const` or `constexpr` on a local | 412 | do it: the same task |
| `f(void)`, `<math.h>`, `0` for a pointer | 292 lines | do it: `tasks/archive/2026/12/31/cpp-small-spellings.md` |
| Loops to range `for`; locals with no value | 53 and 198 | part of it, by hand: the same task |
| `static` on what one file uses | 1,034 | leave: each demo is one file, so the word would be on every function and tell a reader nothing |
| C arrays to `std::array`; C casts | 445 and 471 | leave: decided earlier that day, the book's vectors and OpenGL's types |
| One variable a declaration | 67 | leave: `GLfloat x, y, z` is how the book writes a point |
| `enum class` for menu values | 93 values | leave: GLUT passes the choice as an `int`, so each use would need a cast |
| `constexpr` functions in `math3d.h` | 89 | leave: no demo has a matrix or a normal that is known when it compiles |
| One shared `ChangeSize` | many repeats | leave: setting up the projection is part of what each demo shows |

## Checks

- With `const` and `constexpr` everywhere the compiler accepts them, the copy builds
  with g++ and Clang, `make lint` is clean, and all 88 demos give the same frames and
  OpenGL state as before (`tools/probe_demo_frames.sh`).
- The four other fixes together build with Clang. Their frames were not compared, except
  in the two samples.
- The samples, `chapt05/shadow` and `chapt18/hdrbloom`, are commit `e566b52`: the same
  frames, lint clean.
- Not checked: macOS and Windows. GitHub builds both when the branch is pushed.
