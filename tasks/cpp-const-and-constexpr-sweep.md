# Investigate: how much further the C++ can be modernized, starting with const and constexpr

**Status:** in progress (go-ahead: William Emerison Six <billsix@gmail.com>,
2026-12-31). An investigation: it changes no demo on `master`; the two samples are on
the branch `cpp-const-and-constexpr-sweep`

**Priority:** 3

**Difficulty:** 4

**Created:** 2026-12-31

## BLUF

The modernization so far covered the shared library, file loading, memory and named
constants. No pass has gone through the demos for `const` and `constexpr`. Done means a
decision for each kind of change below (sweep it, sweep part of it, or leave it, with
the reason), a sample demo converted so the maintainer can see how it reads, and a
follow-on task for each kind he accepts.

## Context (read first)

- `CLAUDE.md`, "Conventions": what a demo draws and how it calls OpenGL stay as in the
  book; the code around that is modern C++. Chapters 19, 20 and 22 are not built here
  and are not edited.
- The maintainer's C++ standard (`cpp-coding-standard.md` in
  github.com/billsix/runClaudeInContainer): `const` by default for locals, `constexpr`
  for compile-time constants, no top-level `const` on a parameter.
- `c-modernization-sweep.md` in the same repository: where these changes must not be
  made.
- What was already done: `tasks/archive/2026/12/31/`.

## What a first measurement found (2026-12-31, at `00abd81`)

Measured on a scratch copy with Clang 23 over the 91 first-party files the Linux build
compiles. Nothing in the repository was changed.

| Change | Found by | Count |
| -- | -- | -- |
| Local variables that can be `const` | clang-tidy `misc-const-correctness` | 320 reports in 74 files |
| Of the `const` locals, those that can be `constexpr` | trying it with the compiler | 77 of 324 |
| Global declarations that can be `constexpr` | trying it with the compiler | 140 of 486 tried |
| Functions and globals used in one file only (`static`, or an unnamed namespace) | clang-tidy `misc-use-internal-linkage` | 1,034 in 88 files |
| Locals with no initial value | clang-tidy `cppcoreguidelines-init-variables` | 198 in 46 files |
| C arrays | clang-tidy `modernize-avoid-c-arrays` | 445 in 73 files |
| C casts | clang-tidy `modernize-avoid-c-style-cast` | 471 in 74 files |
| `f(void)` | clang-tidy `modernize-redundant-void-arg` | 182 in 94 files |
| `<math.h>` for `<cmath>` | clang-tidy `modernize-deprecated-headers` | 86 in 62 files |
| Several variables in one declaration | clang-tidy `readability-isolate-declaration` | 67 in 37 files |
| Loops that can be range `for` | clang-tidy `modernize-loop-convert` | 53 in 23 files |
| `0` or `NULL` for `nullptr` | clang-tidy `modernize-use-nullptr` | 42 in 14 files |

Three facts about the tools:

- **clang-tidy applies the `const` fix to locals by itself.** With `--fix` it changed
  314 lines in 73 files, and all 91 files still compile. It writes `float const x`; the
  house form is `const float x`, so the sweep needs a second step (clang-format's
  `QualifierAlignment: Left` is worth trying).
- **clang-tidy has no check for `constexpr`, or for a global that never changes.** The
  method that worked: put the keyword on one declaration at a time and keep it when the
  file compiles. It took about a minute on 24 cores.
- **122 of those 140 globals are arrays**, mostly light and material colors
  (`GLfloat whiteLight[]`) and tables of names. 22 are pointers or arrays of pointers;
  judge those by hand.

The 120 globals not tried are the ones not at the start of a line, those already
`static` or `extern`, and further names in one declaration.

## Plan

1. Run the measurement again with a script under
   `tasks/adhoc/cpp-const-and-constexpr-sweep/`, since the counts above came from
   scratch scripts that were not kept. Include the 120 globals that were not tried.
2. Read the findings by kind, with a sample of each in its demo, and judge which make a
   demo easier to follow for a reader of the book.
3. Check the hazards: a macOS or Windows header that declares a parameter without
   `const` (`gluTessCallback` differed that way), so that a `const` array compiles here
   and not there; a declaration with several names, where the keyword reaches all of
   them; code under `#ifdef` that the Linux compiler never sees.
4. Look past the tools, by reading: `constexpr` functions in `math3d.h`, `enum class`
   for the menu constants, repeated `ChangeSize` and lighting code, and output
   parameters that could be return values.
5. Convert one small demo and one large one on a branch, for the maintainer to read.
6. Write the decisions down and one follow-on task per accepted kind, each with its
   check: `tools/probe_demo_frames.sh` gives identical logs, `make lint` is clean, and
   the CI builds on macOS and Windows pass. An accepted clang-tidy check is turned on in
   `.clang-tidy`, so the code stays that way.

## Open questions

None that block the investigation. Its result brings the questions.
